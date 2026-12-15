package app.ahjin.aks;
import android.content.*;
import android.graphics.*;
import android.graphics.drawable.*;
import android.view.*;
import android.widget.*;

final class Ui {
    static final int BG = 0xff10151c, PANEL = 0xff1c2430, KEY = 0xff303b49, MINT = 0xff89f1cb,
                     WHITE = 0xfff5f7f8, DIM = 0xffb0bdca, INK = 0xff10201d, ACCENT = 0xffc4b9ff;
    static final String DEFAULT = "Friendly, confident English with short, clear sentences";
    static SharedPreferences prefs(Context c) { return c.getSharedPreferences("settings", 0); }
    static int dp(Context c, int n) {
        return Math.round(c.getResources().getDisplayMetrics().density * n);
    }
    static GradientDrawable shape(Context c, int color, int radius) {
        GradientDrawable g = new GradientDrawable();
        g.setColor(color);
        g.setCornerRadius(dp(c, radius));
        return g;
    }
    static LinearLayout box(Context c, boolean vertical) {
        LinearLayout l = new LinearLayout(c);
        l.setOrientation(vertical ? LinearLayout.VERTICAL : LinearLayout.HORIZONTAL);
        l.setGravity(Gravity.CENTER_VERTICAL);
        return l;
    }
    static TextView label(Context c, String s, int size, int color, boolean bold) {
        TextView v = new TextView(c);
        v.setText(s);
        v.setTextSize(size);
        v.setTextColor(color);
        if (bold)
            v.setTypeface(Typeface.create("sans-serif-medium", Typeface.NORMAL));
        v.setGravity(Gravity.CENTER_VERTICAL);
        return v;
    }
    static TextView button(Context c, String name, int size, int bg, int color,
                           View.OnClickListener listener) {
        TextView v = label(c, name, size, color, true);
        v.setGravity(Gravity.CENTER);
        v.setSingleLine();
        v.setEllipsize(android.text.TextUtils.TruncateAt.END);
        v.setBackground(new RippleDrawable(android.content.res.ColorStateList.valueOf(0x55ffffff),
                                           shape(c, bg, 10), null));
        v.setOnClickListener(listener);
        v.setFocusable(true);
        v.setAccessibilityDelegate(new View.AccessibilityDelegate() {
            public void onInitializeAccessibilityNodeInfo(
                View host, android.view.accessibility.AccessibilityNodeInfo info) {
                super.onInitializeAccessibilityNodeInfo(host, info);
                info.setClassName("android.widget.Button");
            }
        });
        return v;
    }
    static void cell(LinearLayout parent, View child, float weight, int height, int gap) {
        Context c = parent.getContext();
        LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(0, dp(c, height), weight);
        int m = dp(c, gap);
        p.setMargins(m, m, m, m);
        parent.addView(child, p);
    }
    static void block(LinearLayout parent, View child, int height, int gap) {
        Context c = parent.getContext();
        LinearLayout.LayoutParams p =
            new LinearLayout.LayoutParams(-1, height < 0 ? -2 : dp(c, height));
        p.topMargin = dp(c, gap);
        parent.addView(child, p);
    }
    static boolean draftOK(String s) {
        return s != null && !s.trim().isEmpty() && s.length() <= 2000 && s.matches("[ -~]+") &&
            !s.trim().startsWith("/") && !s.contains("<|");
    }
}
