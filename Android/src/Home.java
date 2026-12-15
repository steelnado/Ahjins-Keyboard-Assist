package app.ahjin.aks;
import android.app.*;
import android.content.*;
import android.os.*;
import android.text.*;
import android.view.*;
import android.view.inputmethod.*;
import android.widget.*;
import static app.ahjin.aks.Ui.*;

public final class Home extends Activity {
    private LinearLayout page;
    private EditText input, tone;
    private TextView status, enable, pick, modeButton, result, preview, apply;
    private int style;
    private long job;
    private int tests;
    private InputMethodManager imm;
    private void add(View v, int h, int gap) { block(page, v, h, gap); }
    private void section(String text) {
        TextView title = label(this, text, 12, MINT, true);
        title.setLetterSpacing(.14f);
        add(title, -1, 28);
    }
    private EditText field(String hint, String text, int type) {
        EditText v = new EditText(this);
        v.setTextSize(17);
        v.setTextColor(WHITE);
        v.setHintTextColor(DIM);
        v.setHint(hint);
        v.setBackground(shape(this, PANEL, 15));
        int a = dp(this, 15);
        v.setPadding(a, a, a, a);
        v.setSingleLine(true);
        v.setInputType(type);
        v.setText(text);
        v.setSelection(text.length());
        return v;
    }
    private void toggle(String title, String key) {
        Switch s = new Switch(this);
        s.setText(title);
        s.setTextColor(WHITE);
        s.setTextSize(16);
        s.setChecked(prefs(this).getBoolean(key, true));
        s.setOnCheckedChangeListener((v, b) -> prefs(this).edit().putBoolean(key, b).apply());
        add(s, 52, 4);
    }
    private void cancel() {
        if (job != 0) {
            Local.cancel(job);
            job = 0;
            preview.setText("Preview rewrite");
            result.setText("Canceled. Your draft is unchanged.");
        }
    }
    private void showStyle() {
        modeButton.setText(Words.modes[style] + "    ▾");
        apply.setText("Use on keyboard");
    }
    private void styles() {
        cancel();
        new AlertDialog.Builder(this)
            .setTitle("Preview style")
            .setSingleChoiceItems(Words.modes, style,
                                  (d, i) -> {
                                      if (i == 0) {
                                          prefs(this).edit().putInt("mode", 0).apply();
                                          result.setText("Normal typing is on.");
                                      } else {
                                          style = i;
                                          showStyle();
                                          result.setText("Tap Preview rewrite to try this style.");
                                      }
                                      d.dismiss();
                                  })
            .setNegativeButton("Close", null)
            .show();
    }
    private boolean saveTone() {
        String s = tone.getText().toString().trim();
        if (s.length() < 2 || s.length() > 120 || !s.matches("[a-zA-Z0-9 ,.'!?()&-]+")) {
            tone.setError("Use a short English description, up to 120 characters.");
            return false;
        }
        prefs(this).edit().putString("tone", s).apply();
        return true;
    }
    private void preview() {
        if (job != 0) {
            cancel();
            return;
        }
        String s = input.getText().toString();
        if (!draftOK(s)) {
            result.setText("Enter one English line using plain keyboard characters.");
            return;
        }
        if (style == 29 && !saveTone())
            return;
        preview.setText("Cancel");
        result.setText("Rewriting on your phone… First use can take longer.");
        job = Local.submit(this, style, s, (answer, problem) -> {
            job = 0;
            preview.setText("Preview rewrite");
            result.setText(problem == null ? answer : problem);
        });
    }
    @Override
    protected void onCreate(Bundle saved) {
        super.onCreate(saved);
        imm = (InputMethodManager)getSystemService(INPUT_METHOD_SERVICE);
        ScrollView scroll = new ScrollView(this);
        scroll.setFillViewport(true);
        scroll.setOnApplyWindowInsetsListener((v, w) -> {
            v.setPadding(w.getSystemWindowInsetLeft(), w.getSystemWindowInsetTop(),
                         w.getSystemWindowInsetRight(), w.getSystemWindowInsetBottom());
            return w.consumeSystemWindowInsets();
        });
        page = box(this, true);
        page.setGravity(Gravity.TOP);
        int p = dp(this, 21);
        page.setPadding(p, p, p, p * 2);
        scroll.addView(page);
        setContentView(scroll);
        LinearLayout head = box(this, false);
        ImageView mark = new ImageView(this);
        mark.setImageResource(
            getResources().getIdentifier("aka_mark", "drawable", getPackageName()));
        head.addView(mark, dp(this, 51), dp(this, 51));
        TextView logo = label(this, " AKA", 35, WHITE, true);
        logo.setLetterSpacing(-.045f);
        cell(head, logo, 1.5f, 44, 0);
        status = label(this, "", 13, MINT, true);
        status.setGravity(Gravity.CENTER);
        status.setBackground(shape(this, 0xff203933, 18));
        cell(head, status, 1, 32, 0);
        add(head, -1, 0);
        add(label(this, "Ahjin’s Keyboard Assist", 17, DIM, false), -1, 2);
        section("KEYBOARD SETUP");
        LinearLayout setup = box(this, false);
        enable = button(
            this, "1   Enable AKA", 15, MINT, INK,
            v -> startActivity(new Intent(android.provider.Settings.ACTION_INPUT_METHOD_SETTINGS)));
        pick = button(this, "2   Choose AKA", 15, KEY, WHITE, v -> imm.showInputMethodPicker());
        cell(setup, enable, 1, 48, 3);
        cell(setup, pick, 1, 48, 3);
        add(setup, -1, 9);
        add(label(this,
                  "Tap the mode name above the keys to switch styles. Hold space to change " +
                  "keyboards.",
                  14, DIM, false),
            -1, 9);
        section("TRY A REWRITE");
        style = Math.max(1, prefs(this).getInt("mode", 4));
        if (prefs(this).getInt("mode", 0) == 0)
            style = 4;
        modeButton = button(this, "", 16, KEY, WHITE, v -> styles());
        modeButton.setGravity(Gravity.CENTER_VERTICAL);
        modeButton.setPadding(dp(this, 15), 0, 0, 0);
        add(modeButton, 48, 11);
        input = field("Write a test message", "hi how are u",
                      InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS);
        input.setImeOptions(EditorInfo.IME_ACTION_SEND | EditorInfo.IME_FLAG_NO_EXTRACT_UI);
        input.setOnEditorActionListener((v, action, event) -> {
            if (action != EditorInfo.IME_ACTION_SEND)
                return false;
            result.setText("Local test " + (++tests) + "  ·  " + v.getText());
            v.setText("");
            return true;
        });
        add(input, 58, 9);
        LinearLayout actions = box(this, false);
        preview = button(this, "Preview rewrite", 15, MINT, INK, v -> preview());
        apply = button(this, "", 15, KEY, WHITE, v -> {
            if (style == 29 && !saveTone())
                return;
            cancel();
            prefs(this).edit().putInt("mode", style).apply();
            apply.setText("Style enabled");
            result.setText("Keyboard set to " + Words.modes[style] + ". Open a chat to use it.");
            imm.hideSoftInputFromWindow(input.getWindowToken(), 0);
        });
        cell(actions, preview, 1, 48, 3);
        cell(actions, apply, 1, 48, 3);
        add(actions, -1, 8);
        showStyle();
        result =
            label(this, "Your preview stays here. Nothing in this test box is sent to another app.",
                  15, ACCENT, false);
        result.setTextIsSelectable(true);
        result.setAccessibilityLiveRegion(View.ACCESSIBILITY_LIVE_REGION_POLITE);
        result.setMinHeight(dp(this, 56));
        add(result, -1, 7);
        input.addTextChangedListener(new TextWatcher() {
            public void onTextChanged(CharSequence s, int a, int b, int c) { cancel(); }
            public void beforeTextChanged(CharSequence s, int a, int b, int c) {}
            public void afterTextChanged(Editable e) {}
        });
        add(button(this, "Saved sentences for this style", 15, PANEL, MINT, v -> {
                cancel();
                Saved.show(this, style);
            }), 46, 6);
        section("TYPING");
        toggle("Send after rewriting", "send");
        add(label(this,
                  "AI send waits for the rewrite and sends it once. If the app doesn’t offer " +
                  "Send, review the draft and send it yourself. AI can change meaning.",
                  14, DIM, false),
            -1, 0);
        toggle("Shortcuts in Normal mode", "slang");
        add(label(this, "ik → idk     ix → idc     wy → wyd", 14, DIM, false), -1, 0);
        section("MY STYLE");
        tone = field("Describe a voice", prefs(this).getString("tone", DEFAULT),
                     InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_URI);
        tone.setFilters(new InputFilter[] {new InputFilter.LengthFilter(120)});
        tone.setSelection(0);
        add(tone, 58, 11);
        add(button(this, "Save and preview my style", 15, KEY, MINT, v -> {
                if (saveTone()) {
                    cancel();
                    style = 29;
                    showStyle();
                    preview();
                }
            }), 48, 9);
        section("ON THIS DEVICE");
        add(label(this,
                  "AKA 6.0  ·  LiquidAI LFM2.5 350M\nAKA keeps no typing history and has no " +
                  "internet permission. It reads the active draft to rewrite it. Use a trusted " +
                  "keyboard for private fields.",
                  14, DIM, false),
            -1, 10);
        add(button(this, "Model and software licenses", 14, PANEL, WHITE, v -> licenses()), 46, 15);
    }
    private void licenses() {
        StringBuilder s = new StringBuilder();
        for (String file : new String[] {"LFM-License.txt", "llama-license.txt", "Word-data.txt"}) {
            try (java.io.BufferedReader in = new java.io.BufferedReader(
                     new java.io.InputStreamReader(getAssets().open(file)))) {
                String line;
                while ((line = in.readLine()) != null)
                    s.append(line).append('\n');
            } catch (Exception ignored) {
            }
        }
        new AlertDialog.Builder(this)
            .setTitle("Licenses")
            .setMessage(s.toString())
            .setPositiveButton("Done", null)
            .show();
    }
    @Override
    protected void onPause() {
        cancel();
        super.onPause();
    }
    @Override
    protected void onResume() {
        super.onResume();
        update();
    }
    @Override
    public void onWindowFocusChanged(boolean focus) {
        super.onWindowFocusChanged(focus);
        if (focus)
            update();
    }
    private void update() {
        boolean enabled = false;
        for (InputMethodInfo i : imm.getEnabledInputMethodList())
            if (i.getPackageName().equals(getPackageName()))
                enabled = true;
        String cur = android.provider.Settings.Secure.getString(getContentResolver(),
                                                                "default_input_method");
        boolean on = cur != null && cur.startsWith(getPackageName() + "/");
        status.setText(on ? "Active" : enabled ? "Enabled" : "Setup needed");
        enable.setText(enabled ? "1   Enabled  ✓" : "1   Enable AKA");
        pick.setText(on ? "2   Active  ✓" : "2   Choose AKA");
    }
}
