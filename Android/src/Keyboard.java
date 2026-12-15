package app.ahjin.aks;

import android.inputmethodservice.InputMethodService;
import android.os.*;
import android.text.InputType;
import android.view.*;
import android.view.inputmethod.*;
import android.widget.*;
import static app.ahjin.aks.Ui.*;
import static android.view.inputmethod.EditorInfo.*;

public final class Keyboard extends InputMethodService {
    private LinearLayout board, bar;
    private boolean shift, caps, symbols, extra, plain, picking;
    private int mode, action, h;
    private long lastSubmit;
    private long job, session;
    private String notice = "", after = "", undo = "";
    private final Handler ui = new Handler(Looper.getMainLooper());
    private final Runnable hideNote = () -> {
        notice = "";
        toolbar();
    };
    private final Runnable repeat = new Runnable() {
        public void run() {
            erase();
            ui.postDelayed(this, 62);
        }
    };

    @Override
    public boolean onEvaluateFullscreenMode() {
        return false;
    }
    @Override
    public View onCreateInputView() {
        board = box(this, true);
        board.setBackgroundColor(BG);
        int inset = dp(this, 3);
        board.setPadding(inset, 0, inset, inset);
        // On edge-to-edge IME windows, reserve only the part of the navigation bar
        // overlapping our actual window (gesture and three-button modes differ).
        if (Build.VERSION.SDK_INT >= 30) {
            board.setOnApplyWindowInsetsListener((view, w) -> {
                android.graphics.Insets bars = w.getInsets(WindowInsets.Type.navigationBars());
                view.setPadding(inset + bars.left, 0, inset + bars.right, inset + bars.bottom);
                return w;
            });
            board.addOnAttachStateChangeListener(new View.OnAttachStateChangeListener() {
                public void onViewAttachedToWindow(View v) { v.requestApplyInsets(); }
                public void onViewDetachedFromWindow(View v) {}
            });
        }
        render();
        return board;
    }
    @Override
    public void onStartInput(EditorInfo info, boolean restarting) {
        super.onStartInput(info, restarting);
        reset();
        int type = info.inputType & InputType.TYPE_MASK_CLASS;
        int variant = info.inputType & InputType.TYPE_MASK_VARIATION;
        plain = type != InputType.TYPE_CLASS_TEXT ||
                variant == InputType.TYPE_TEXT_VARIATION_PASSWORD ||
                variant == InputType.TYPE_TEXT_VARIATION_VISIBLE_PASSWORD ||
                variant == InputType.TYPE_TEXT_VARIATION_WEB_PASSWORD ||
                variant == InputType.TYPE_TEXT_VARIATION_EMAIL_ADDRESS ||
                variant == InputType.TYPE_TEXT_VARIATION_WEB_EMAIL_ADDRESS ||
                variant == InputType.TYPE_TEXT_VARIATION_URI;
        action = info.imeOptions & IME_MASK_ACTION;
        if ((info.imeOptions & IME_FLAG_NO_ENTER_ACTION) != 0)
            action = IME_ACTION_NONE;
        symbols = type == InputType.TYPE_CLASS_NUMBER || type == InputType.TYPE_CLASS_PHONE;
        shift = caps = extra = picking = false;
        mode = plain ? 0 : prefs(this).getInt("mode", 0);
        render();
    }
    @Override
    public void onStartInputView(EditorInfo e, boolean restart) {
        super.onStartInputView(e, restart);
        mode = plain ? 0 : prefs(this).getInt("mode", 0);
        render();
    }
    private void reset() {
        session++;
        lastSubmit = 0;
        cancel();
        ui.removeCallbacks(repeat);
        ui.removeCallbacks(hideNote);
        notice = after = undo = "";
    }
    @Override
    public void onFinishInputView(boolean finishing) {
        reset();
        super.onFinishInputView(finishing);
    }
    @Override
    public void onWindowHidden() {
        reset();
        super.onWindowHidden();
    }
    @Override
    public void onFinishInput() {
        reset();
        super.onFinishInput();
    }
    @Override
    public void onDestroy() {
        reset();
        super.onDestroy();
    }
    @Override
    public void onUpdateSelection(int os, int oe, int ns, int ne, int cs, int ce) {
        super.onUpdateSelection(os, oe, ns, ne, cs, ce);
        if (job != 0 && (ns != expectedCursor || ne != expectedCursor)) {
            cancel();
            note("Draft changed. Canceled.");
        }
    }
    private int expectedCursor;
    private void cancel() {
        if (job != 0) {
            Local.cancel(job);
            job = 0;
            toolbar();
        }
    }
    private void note(String s) {
        ui.removeCallbacks(hideNote);
        notice = s;
        toolbar();
        ui.postDelayed(hideNote, 3300);
    }
    private void switchKeys() {
        cancel();
        ((InputMethodManager)getSystemService(INPUT_METHOD_SERVICE)).showInputMethodPicker();
    }
    private void choose(int i) {
        cancel();
        mode = i;
        prefs(this).edit().putInt("mode", i).apply();
        picking = false;
        notice = undo = after = "";
        render();
    }
    private void toolbar() {
        if (bar == null)
            return;
        bar.removeAllViews();
        if (job != 0) {
            cell(bar, label(this, "   Rewriting on device…", 15, MINT, true), 3, 38, 3);
            cell(bar, button(this, "Cancel", 14, KEY, WHITE, v -> cancel()), 1, 38, 3);
        } else if (picking) {
            cell(bar, label(this, "   Writing mode", 16, WHITE, true), 3, 38, 3);
            cell(bar, button(this, "Close", 14, KEY, WHITE, v -> {
                     picking = false;
                     render();
                 }), 1, 38, 3);
        } else if (!notice.isEmpty()) {
            TextView message = label(this, notice, 13, MINT, true);
            message.setGravity(Gravity.CENTER);
            message.setOnClickListener(v -> hideNote.run());
            message.setAccessibilityLiveRegion(View.ACCESSIBILITY_LIVE_REGION_POLITE);
            cell(bar, message, 1, 38, 3);
        } else {
            cell(bar, button(this, "AKA", 14, PANEL, MINT, v -> switchKeys()), 1, 38, 3);
            if (plain)
                cell(bar, label(this, "   Standard typing", 14, DIM, false), 4, 38, 3);
            else {
                cell(bar,
                     button(this, Words.modes[mode] + "  ▾", 14, PANEL, mode == 0 ? WHITE : MINT,
                            v -> {
                                picking = true;
                                render();
                            }),
                     3.5f, 38, 3);
                cell(bar,
                     button(this,
                            mode == 0   ? "Shortcuts"
                            : canSend() ? "Auto-send"
                                        : "Rewrite",
                            12, PANEL, ACCENT,
                            v -> {
                                if (mode == 0)
                                    note(prefs(this).getBoolean("slang", true)
                                             ? "Try ik + space for idk. Hold AKA for settings."
                                             : "Shortcuts off. Hold AKA for settings.");
                                else if (action == IME_ACTION_SEND) {
                                    prefs(this).edit().putBoolean("send", !canSend()).apply();
                                    render();
                                } else
                                    note("This app doesn’t offer Send. Tap its send button after " +
                                         "rewriting.");
                            }),
                     1.6f, 38, 3);
            }
            bar.getChildAt(0).setOnLongClickListener(v -> {
                cancel();
                startActivity(new android.content.Intent(this, Home.class)
                                  .addFlags(android.content.Intent.FLAG_ACTIVITY_NEW_TASK));
                return true;
            });
        }
    }
    private boolean canSend() {
        return action == IME_ACTION_SEND && prefs(this).getBoolean("send", true);
    }
    private LinearLayout row() {
        LinearLayout row = box(this, false);
        board.addView(row);
        return row;
    }
    private TextView key(LinearLayout row, String s, float weight, int bg, int color, int size,
                         Runnable click) {
        TextView v = button(this, s, size, bg, color, x -> click.run());
        cell(row, v, weight, h, 2);
        return v;
    }
    private void letters(LinearLayout line, String chars) {
        for (int i = 0; i < chars.length(); i++) {
            String s = chars.substring(i, i + 1);
            final String value = (shift || caps) ? s.toUpperCase(java.util.Locale.US) : s;
            key(line, value, 1, KEY, WHITE, 20, () -> type(value));
        }
    }
    private void render() {
        if (board == null)
            return;
        ui.removeCallbacks(repeat);
        board.removeAllViews();
        h = Math.min(51,
                     Math.max(31, (getResources().getConfiguration().screenHeightDp - 210) / 6));
        bar = row();
        toolbar();
        if (picking) {
            ScrollView scroll = new ScrollView(this);
            LinearLayout entries = box(this, true);
            scroll.addView(entries);
            block(board, scroll, (h + 4) * 4, 0);
            for (int i = 0; i < Words.modes.length; i += 2) {
                LinearLayout line = box(this, false);
                entries.addView(line);
                for (int j = i; j < i + 2; j++) {
                    final int n = j;
                    key(line, Words.modes[n], 1, n == mode ? MINT : KEY, n == mode ? INK : WHITE,
                        14, () -> choose(n));
                }
            }
            scroll.post(() -> scroll.scrollTo(0, dp(this, Math.max(0, mode / 2 - 1) * (h + 4))));
            return;
        }
        letters(row(), symbols ? (extra ? "~\u0060|•√π÷×{}" : "1234567890") : "qwertyuiop");
        LinearLayout line = row();
        int margin = getResources().getDisplayMetrics().widthPixels / 21;
        line.setPadding(margin, 0, margin, 0);
        letters(line, symbols ? (extra ? "€£¥^°=+[]" : "@#$%&-+()") : "asdfghjkl");
        line = row();
        TextView sh = key(line,
                          symbols ? (extra ? "123" : "#+=")
                          : caps  ? "⇪"
                                  : "⇧",
                          1.48f, (shift || caps) ? MINT : PANEL, (shift || caps) ? INK : WHITE,
                          symbols ? 15 : 22, () -> {
                              if (symbols)
                                  extra = !extra;
                              else if (caps)
                                  caps = false;
                              else
                                  shift = !shift;
                              render();
                          });
        sh.setContentDescription(symbols ? "More symbols" : "Shift");
        sh.setOnLongClickListener(v -> {
            if (!symbols) {
                caps = !caps;
                shift = false;
                render();
            }
            return true;
        });
        letters(line, symbols ? (extra ? "<>\\_\":;" : "*!?/'\":") : "zxcvbnm");
        TextView del = key(line, "⌫", 1.48f, PANEL, WHITE, 21, this::erase);
        del.setContentDescription("Backspace");
        del.setOnLongClickListener(v -> {
            ui.post(repeat);
            return true;
        });
        del.setOnTouchListener((v, e) -> {
            if (e.getActionMasked() == MotionEvent.ACTION_UP ||
                e.getActionMasked() == MotionEvent.ACTION_CANCEL)
                ui.removeCallbacks(repeat);
            return false;
        });
        line = row();
        key(line, symbols ? "ABC" : "123", 1.6f, PANEL, WHITE, 15, () -> {
            symbols = !symbols;
            shift = caps = extra = false;
            render();
        });
        key(line, ",", 1, KEY, WHITE, 21, () -> type(","));
        TextView space = key(line, "space", 4.2f, KEY, DIM, 14, () -> type(" "));
        space.setOnLongClickListener(v -> {
            switchKeys();
            return true;
        });
        key(line, ".", 1, KEY, WHITE, 21, () -> type("."));
        String label = mode != 0                     ? (canSend() ? "AI send" : "Rewrite")
                       : action == IME_ACTION_SEND   ? "Send"
                       : action == IME_ACTION_SEARCH ? "Search"
                       : action == IME_ACTION_NEXT   ? "Next"
                       : action == IME_ACTION_DONE   ? "Done"
                       : action == IME_ACTION_GO     ? "Go"
                                                     : "↵";
        key(line, label, 2.2f, MINT, INK, 15, this::enter);
    }
    private void type(String key) {
        cancel();
        if (!notice.isEmpty()) {
            ui.removeCallbacks(hideNote);
            hideNote.run();
        }
        InputConnection ic = getCurrentInputConnection();
        if (ic == null)
            return;
        undo = after = "";
        if (!plain && mode == 0 && " .,!?".contains(key) && prefs(this).getBoolean("slang", true)) {
            CharSequence before = ic.getTextBeforeCursor(65, 0), selection = ic.getSelectedText(0);
            if (before != null && (selection == null || selection.length() == 0)) {
                String line = before.toString();
                int pos = line.length();
                while (pos > 0 && Character.isLetterOrDigit(line.charAt(pos - 1)))
                    pos--;
                String word = line.substring(pos);
                String fixed = Words.fix(word);
                if (!word.equals(fixed) &&
                    (pos == 0 || Character.isWhitespace(line.charAt(pos - 1)))) {
                    ic.beginBatchEdit();
                    try {
                        if (ic.deleteSurroundingText(word.length(), 0)) {
                            undo = word;
                            after = fixed + key;
                            ic.commitText(after, 1);
                            return;
                        }
                    } finally {
                        ic.endBatchEdit();
                    }
                }
            }
        }
        ic.commitText(key, 1);
        if (shift) {
            shift = false;
            render();
        }
    }
    private void erase() {
        cancel();
        InputConnection ic = getCurrentInputConnection();
        if (ic == null)
            return;
        if (!after.isEmpty() && safe(ic.getSelectedText(0)).isEmpty() &&
            after.contentEquals(safe(ic.getTextBeforeCursor(after.length(), 0)))) {
            ic.beginBatchEdit();
            try {
                if (ic.deleteSurroundingText(after.length(), 0))
                    ic.commitText(undo, 1);
            } finally {
                ic.endBatchEdit();
            }
        } else
            sendDownUpKeyEvents(KeyEvent.KEYCODE_DEL);
        after = undo = "";
    }
    private static String safe(CharSequence value) { return value == null ? "" : value.toString(); }
    private String snapshot(InputConnection ic) {
        ExtractedTextRequest request = new ExtractedTextRequest();
        request.hintMaxChars = 2002;
        request.hintMaxLines = 3;
        ExtractedText e = ic.getExtractedText(request, 0);
        if (e == null || e.text == null || e.startOffset != 0 || e.partialStartOffset >= 0 ||
            e.selectionStart != e.selectionEnd || e.selectionEnd != e.text.length())
            return null;
        CharSequence tail = ic.getTextAfterCursor(1, 0);
        if (tail == null || tail.length() != 0)
            return null;
        return e.text.toString();
    }
    private void enter() {
        InputConnection ic = getCurrentInputConnection();
        if (ic == null || job != 0)
            return;
        undo = after = "";
        if (mode == 0 || plain) {
            if (!sendDefaultEditorAction(true))
                sendDownUpKeyEvents(KeyEvent.KEYCODE_ENTER);
            return;
        }
        if (SystemClock.uptimeMillis() - lastSubmit < 500)
            return;
        String text = snapshot(ic);
        if (!draftOK(text)) {
            note("Use one English line and place the cursor at the end.");
            return;
        }
        final long ticket = session;
        final boolean send = canSend();
        lastSubmit = SystemClock.uptimeMillis();
        expectedCursor = text.length();
        notice = "";
        job = Local.submit(this, mode, text, (answer, problem) -> {
            if (ticket != session || job == 0)
                return;
            job = 0;
            toolbar();
            if (!isInputViewShown() || getCurrentInputConnection() != ic)
                return;
            if (problem != null) {
                note(problem);
                return;
            }
            if (!text.equals(snapshot(ic))) {
                note("Draft changed. Canceled.");
                return;
            }
            if (!ic.setSelection(0, text.length())) {
                note("This field doesn’t support replacing text.");
                return;
            }
            CharSequence selected = ic.getSelectedText(0);
            if (selected == null || !text.contentEquals(selected) || ticket != session ||
                getCurrentInputConnection() != ic) {
                if (ticket == session)
                    ic.setSelection(text.length(), text.length());
                note("Couldn’t confirm the selection. Nothing sent.");
                return;
            }
            if (!ic.commitText(answer, 1)) {
                note("Couldn’t apply the rewrite.");
                return;
            }
            if (!send || !canSend() || ticket != session || !isInputViewShown() ||
                getCurrentInputConnection() != ic || !answer.equals(snapshot(ic)) ||
                !ic.performEditorAction(IME_ACTION_SEND))
                note("Review the draft and tap the app’s Send button.");
        });
        toolbar();
    }
}
