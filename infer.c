// Private llama.cpp context. Only the AKS worker thread calls this interface.
#include "llama.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "infer.h"
static struct llama_model *model;
static struct llama_context *ctx;
static const struct llama_vocab *vocab;
static struct llama_batch_ext *batch;
static int initialized;
static void quiet(enum ggml_log_level level, const char *text, void *data) {
    (void)level;
    (void)text;
    (void)data;
}
void modelClose(void) {
    if (batch)
        llama_batch_ext_free(batch);
    if (ctx)
        llama_free(ctx);
    if (model)
        llama_model_free(model);
    batch = NULL;
    ctx = NULL;
    model = NULL;
    vocab = NULL;
}
int modelOpen(const char *file, int gpu) {
    if (ctx)
        return 1;
    if (!initialized) {
        llama_log_set(quiet, NULL);
#ifdef _WIN32
        char *folder = strdup(file);
        if (!folder)
            return 0;
        char *slash = strrchr(folder, '\\');
        if (!slash) {
            free(folder);
            return 0;
        }
        *slash = 0;
        ggml_backend_load_all_from_path(folder);
        free(folder);
#endif
        llama_backend_init();
        initialized = 1;
    }
    struct llama_model_params params = llama_model_default_params();
    params.n_gpu_layers = gpu ? 99 : 0;
    model = llama_model_load_from_file(file, params);
    if (!model)
        return 0;
    vocab = llama_model_get_vocab(model);
    struct llama_context_params cp = llama_context_default_params();
    cp.n_ctx = 1024;
    cp.n_batch = 256;
    cp.n_ubatch = 128;
    cp.n_threads = 4;
    cp.n_threads_batch = 4;
    cp.no_perf = true;
    ctx = llama_init_from_model(model, cp);
    if (!ctx || (batch = llama_batch_ext_init(ctx)) == NULL) {
        modelClose();
        return 0;
    }
    return 1;
}
static int evalTokens(llama_token *tokens, int n, int pos) {
    llama_batch_ext_clear(batch);
    for (int i = 0; i < n; i++) {
        int index = llama_batch_ext_add_token(batch, 0, tokens[i]);
        llama_pos p = pos + i;
        if (index < 0 || !llama_batch_ext_set_pos(batch, index, &p))
            return 0;
    }
    if (!llama_batch_ext_set_output_logits(batch, n - 1, true))
        return 0;
    return llama_process(ctx, LLAMA_PROCESS_TYPE_DECODE, batch) == 0;
}
int generate(const char *prompt, char *out, size_t cap, int limit, int (*cancel)(void)) {
    if (!ctx || !cap)
        return 0;
    out[0] = 0;
    llama_token tokens[1024];
    int n = llama_tokenize(vocab, prompt, (int)strlen(prompt), tokens, 1024, true, true);
    if (n < 1 || n >= 1000)
        return 0;
    llama_memory_clear(llama_get_memory(ctx), true);
    for (int i = 0; i < n;) {
        int chunk = n - i > 128 ? 128 : n - i;
        if (cancel() || !evalTokens(tokens + i, chunk, i))
            return 0;
        i += chunk;
    }
    int used = 0;
    for (int k = 0; k < limit && n < 1024; k++) {
        if (cancel())
            return 0;
        float *scores = llama_get_logits_ith(ctx, -1);
        if (!scores)
            return 0;
        int count = llama_vocab_n_tokens(vocab);
        llama_token best = 0;
        for (int i = 1; i < count; i++)
            if (scores[i] > scores[best])
                best = i;
        if (llama_vocab_is_eog(vocab, best))
            return k;
        int len = llama_token_to_piece(vocab, best, out + used, (int)cap - used - 1, 0, false);
        if (len < 1)
            return 0;
        used += len;
        out[used] = 0;
        if (!evalTokens(&best, 1, n++))
            return 0;
    }
    return 0;
}
