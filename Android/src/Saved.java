package app.ahjin.aks;
import android.app.*;
import android.content.*;
import android.text.InputType;
import android.widget.*;
import java.util.*;
import static app.ahjin.aks.Ui.*;

final class Saved {
    private static String key(int style) { return "pairs." + style; }
    private static List<String> rows(Context c, int style) {
        String all = prefs(c).getString(key(style), "");
        return all.isEmpty() ? new ArrayList<>() : new ArrayList<>(Arrays.asList(all.split("\n")));
    }
    static String rules(Context c, int style) {
        return "[" + Words.modes[style] + "]\n" + prefs(c).getString(key(style), "");
    }
    static void show(Activity a, int style) {
        List<String> list = rows(a, style);
        String[] items = new String[list.size() + 1];
        items[0] = "+   New replacement";
        for (int i = 0; i < list.size(); i++)
            items[i + 1] = list.get(i).replaceFirst(" = ", "   →   ");
        new AlertDialog.Builder(a)
            .setTitle(Words.modes[style])
            .setItems(items, (d, i) -> edit(a, style, list, i - 1))
            .setNegativeButton("Done", null)
            .show();
    }
    private static EditText entry(Activity a, String hint, String value) {
        EditText e = new EditText(a);
        e.setHint(hint);
        e.setText(value);
        // Do not run shortcuts or AI inside the rule editor.
        e.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_URI);
        e.setSingleLine(true);
        return e;
    }
    private static void save(Activity a, int style, List<String> list) {
        prefs(a).edit().putString(key(style), String.join("\n", list)).apply();
    }
    private static String words(String s) {
        return s.toLowerCase(Locale.US).replaceAll("[^a-z0-9_']+", " ").trim();
    }
    private static void edit(Activity a, int style, List<String> list, int index) {
        LinearLayout panel = box(a, true);
        int pad = dp(a, 22);
        panel.setPadding(pad, pad, pad, 0);
        String[] pair = index < 0 ? new String[] {"", ""} : list.get(index).split(" = ", 2);
        EditText from = entry(a, "When I type", pair[0]), to = entry(a, "Replace with", pair[1]);
        block(panel,
              label(a,
                    "Match a full message or one sentence. This wording is stored on this phone " +
                    "and used exactly as saved.",
                    14, DIM, false),
              -1, 0);
        block(panel, from, 58, 10);
        block(panel, to, 58, 8);
        AlertDialog.Builder builder = new AlertDialog.Builder(a)
                                          .setTitle(Words.modes[style])
                                          .setView(panel)
                                          .setPositiveButton("Save", null)
                                          .setNegativeButton("Cancel", null);
        if (index >= 0)
            builder.setNeutralButton("Delete", (d, i) -> {
                list.remove(index);
                save(a, style, list);
                show(a, style);
            });
        AlertDialog dialog = builder.create();
        dialog.show();
        dialog.getButton(AlertDialog.BUTTON_POSITIVE).setOnClickListener(v -> {
            String x = from.getText().toString().trim(), y = to.getText().toString().trim();
            if (!draftOK(x) || x.length() > 255 || x.contains("=") || x.startsWith("#") ||
                x.startsWith(";")) {
                from.setError("Use 1–255 plain English characters without an equals sign.");
                return;
            }
            if (!draftOK(y) || y.length() > 511 || words(x).equals(words(y))) {
                to.setError("Enter different wording, up to 511 plain English characters.");
                return;
            }
            for (int i = 0; i < list.size(); i++)
                if (i != index && list.get(i).split(" = ", 2)[0].equalsIgnoreCase(x)) {
                    from.setError("Edit the existing entry for this sentence.");
                    return;
                }
            if (index < 0 && list.size() >= 128) {
                from.setError("This style has 128 replacements.");
                return;
            }
            String line = x + " = " + y;
            if (index < 0)
                list.add(line);
            else
                list.set(index, line);
            save(a, style, list);
            dialog.dismiss();
            show(a, style);
        });
    }
}
