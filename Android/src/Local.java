package app.ahjin.aks;
import android.content.*;
import android.os.*;
import java.io.*;
import java.util.concurrent.*;

final class Local {
    private static final ExecutorService worker = Executors.newSingleThreadExecutor();
    private static final Handler ui = new Handler(Looper.getMainLooper());
    private static final Runnable release = () -> worker.execute(Local::unload);
    private static long serial;
    private static volatile long active;
    static { System.loadLibrary("aks"); }
    static native void selectJob(long id);
    static native String run(long id, String file, int mode, String input, String tone,
                             String rules);
    static native void unload();
    static native int failedSentence();
    interface Reply {
        void done(String result, String problem);
    }

    static void cancel(long id) {
        if (active == id && id != 0) {
            active = 0;
            selectJob(0);
            ui.postDelayed(release, 3000);
        }
    }
    private static File model(Context c) throws IOException {
        File dst = new File(c.getNoBackupFilesDir(), "lfm-350m-q4-v1.gguf");
        if (dst.isFile() && dst.length() == MODEL_BYTES)
            return dst;
        File tmp = new File(dst.getPath() + ".partial");
        try (InputStream in = c.getAssets().open("model.gguf");
             OutputStream out = new FileOutputStream(tmp)) {
            byte[] buffer = new byte[262144];
            for (int n; (n = in.read(buffer)) >= 0;)
                out.write(buffer, 0, n);
        }
        if (tmp.length() != MODEL_BYTES || !tmp.renameTo(dst)) {
            tmp.delete();
            throw new IOException("Installation incomplete");
        }
        return dst;
    }
    static long submit(Context context, int mode, String input, Reply callback) {
        Context c = context.getApplicationContext();
        String rules = Saved.rules(c, mode);
        String tone = Ui.prefs(c).getString("tone", Ui.DEFAULT);
        if (active != 0) {
            ui.post(() -> callback.done(null, "Another rewrite is running."));
            return -1;
        }
        // Keep a short cancellation window even on a fast, warmed device.
        long earliest = SystemClock.uptimeMillis() + 340;
        long id = ++serial;
        active = id;
        selectJob(id);
        ui.removeCallbacks(release);
        worker.execute(() -> {
            String output = null, problem = null;
            try {
                if (active != id)
                    return;
                File file = model(c);
                if (active != id)
                    return;
                output = run(id, file.getAbsolutePath(), mode, input, tone, rules);
                if (output == null) {
                    int part = failedSentence();
                    problem = part > 0 ? "Sentence " + part +
                                             " held. Try another style or save a replacement."
                                       : "Check the draft or saved sentences.";
                } else if (output.isEmpty())
                    problem = "Could not load AI. Check free memory.";
            } catch (IOException e) {
                problem = "Setup failed. Free up 250 MB and retry.";
            } catch (RuntimeException e) {
                problem = "AI unavailable. Draft unchanged.";
            }
            final String answer = output, message = problem;
            ui.postAtTime(() -> {
                if (active != id)
                    return;
                active = 0;
                ui.postDelayed(release, 20000);
                callback.done(answer, message);
            }, earliest);
        });
        return id;
    }
    private static final long MODEL_BYTES = 219312832L;
}
