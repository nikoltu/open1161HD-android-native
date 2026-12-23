package org.openbw.android;

import android.graphics.Color;
import android.util.TypedValue;
import android.view.Gravity;
import android.widget.FrameLayout;
import android.widget.TextView;
import android.widget.VideoView;

import java.io.File;
import java.io.FileInputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/** SubRip (.srt) subtitles drawn over a playing VideoView. */
final class Subtitles {
    private static final int MAX_BYTES = 256 * 1024;
    private static final Pattern TIME = Pattern.compile(
            "(\\d+):(\\d+):(\\d+)[,.](\\d+)\\s*-->\\s*(\\d+):(\\d+):(\\d+)[,.](\\d+).*");

    static final class Cue {
        final long from, to;
        final String text;
        Cue(long from, long to, String text) { this.from = from; this.to = to; this.text = text; }
    }

    private final List<Cue> cues;
    private TextView view;
    private VideoView video;

    private Subtitles(List<Cue> cues) { this.cues = cues; }

    /** The file's subtitles, or null when it is missing or holds none. */
    static Subtitles load(String path) {
        File f = new File(path);
        if (!f.isFile() || f.length() > MAX_BYTES) return null;
        byte[] b = new byte[(int) f.length()];
        try (FileInputStream in = new FileInputStream(f)) {
            int n = 0;
            while (n < b.length) {
                int r = in.read(b, n, b.length - n);
                if (r < 0) return null;
                n += r;
            }
        } catch (Exception e) {
            return null;
        }
        List<Cue> cues = parse(new String(b, StandardCharsets.UTF_8));
        return cues.isEmpty() ? null : new Subtitles(cues);
    }

    // SC:R's files end their lines with CR CR LF, so every CR goes first.
    static List<Cue> parse(String s) {
        List<Cue> out = new ArrayList<>();
        String[] lines = s.replace("\r", "").replace("\uFEFF", "").split("\n");
        for (int i = 0; i < lines.length; ++i) {
            Matcher m = TIME.matcher(lines[i].trim());
            if (!m.matches()) continue;
            StringBuilder text = new StringBuilder();
            while (i + 1 < lines.length && !lines[i + 1].trim().isEmpty()) {
                if (text.length() > 0) text.append('\n');
                text.append(lines[++i].trim());
            }
            String t = text.toString().replaceAll("<[^>\n]*>", "");
            try {
                if (!t.isEmpty()) out.add(new Cue(ms(m, 1), ms(m, 5), t));
            } catch (NumberFormatException ignored) {
            }
        }
        return out;
    }

    private static long ms(Matcher m, int g) {
        return ((Long.parseLong(m.group(g)) * 60 + Long.parseLong(m.group(g + 1))) * 60
                + Long.parseLong(m.group(g + 2))) * 1000 + Long.parseLong(m.group(g + 3));
    }

    String at(long ms) {
        for (Cue c : cues) if (ms >= c.from && ms < c.to) return c.text;
        return "";
    }

    private final Runnable tick = new Runnable() {
        @Override public void run() {
            if (view == null) return;
            String t = video.isPlaying() ? at(video.getCurrentPosition()) : "";
            if (!t.contentEquals(view.getText())) view.setText(t);
            view.postDelayed(this, 50);
        }
    };

    void attach(FrameLayout wrap, VideoView vv) {
        video = vv;
        view = new TextView(wrap.getContext());
        final int h = wrap.getResources().getDisplayMetrics().heightPixels;
        view.setTextSize(TypedValue.COMPLEX_UNIT_PX, h * 0.045f);
        view.setTextColor(Color.WHITE);
        view.setShadowLayer(h * 0.006f, 0, h * 0.002f, Color.BLACK);
        view.setGravity(Gravity.CENTER);
        view.setPadding(h / 20, h / 100, h / 20, h / 100);
        FrameLayout.LayoutParams lp = new FrameLayout.LayoutParams(FrameLayout.LayoutParams.WRAP_CONTENT,
                FrameLayout.LayoutParams.WRAP_CONTENT, Gravity.BOTTOM | Gravity.CENTER_HORIZONTAL);
        lp.bottomMargin = h / 20;
        wrap.addView(view, lp);
        view.post(tick);
    }

    void stop() {
        if (view != null) view.removeCallbacks(tick);
        view = null;
    }
}
