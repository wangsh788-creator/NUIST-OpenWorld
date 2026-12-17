// Original vector titles for the 90-second Ningliu 219 reel.
// These plates contain typography and linework only. The game footage goes
// directly from the UE frame sequence to the video encoder.
using System;
using System.IO;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Globalization;
using System.Collections.Generic;

static class TrailerCards {
    const int W = 1920, H = 1080;
    static readonly Color White = Color.FromArgb(255, 251, 235);
    static readonly Color Apricot = Color.FromArgb(255, 178, 80);
    static readonly Color Mint = Color.FromArgb(161, 229, 220);
    static readonly Color Ink = Color.FromArgb(5, 20, 35);
    static readonly Dictionary<string, GraphicsPath> cache = new Dictionary<string, GraphicsPath>();

    static float Clamp(float f) { return Math.Max(0f, Math.Min(1f, f)); }

    static float S(float t) {
        t = Clamp(t);
        return t * t * (3 - 2 * t);
    }

    static float Reveal(float t) {
        t = 1 - Clamp(t);
        return 1 - t * t * t;
    }

    static Color A(Color c, float f) { return Color.FromArgb((int)Math.Round(Clamp(f) * 255), c); }

    static float Sin(double x) { return (float)Math.Sin(x); }

    static void Stroke(Graphics g, Color c, float width, float x, float y, float u, float v) {
        using (Pen p = new Pen(c, width)) {
            p.StartCap = p.EndCap = LineCap.Round;
            g.DrawLine(p, x, y, u, v);
        }
    }

    // Draw each run at its ink bounds so that different fonts line up.
    static GraphicsPath Type(string str, string primary, float size, bool bold, float space) {
        string key = str + "|" + primary + "|" + size + "|" + bold + "|" + space;
        GraphicsPath saved;
        if (cache.TryGetValue(key, out saved))
            return saved;
        string name = primary;
        FontFamily font;
        try {
            font = new FontFamily(name);
        } catch (ArgumentException) {
            name = primary.StartsWith("ST") ? "KaiTi" : "Microsoft YaHei";
            font = new FontFamily(name);
        }
        GraphicsPath result = new GraphicsPath(FillMode.Winding);
        using (font) using (StringFormat fmt = (StringFormat)StringFormat.GenericTypographic.Clone()) {
            int style = bold && font.IsStyleAvailable(FontStyle.Bold) ? 1 : 0;
            if (space == 0)
                result.AddString(str, font, style, size, PointF.Empty, fmt);
            else {
                float start = 0;
                foreach (char c in str) {
                    result.AddString(c.ToString(), font, style, size, new PointF(start, 0), fmt);
                    start += size + space;
                }
            }
        }
        RectangleF r = result.GetBounds();
        using (Matrix shift = new Matrix()) {
            shift.Translate(-r.X, -r.Y);
            result.Transform(shift);
        }
        cache.Add(key, result);
        return result;
    }

    static float Text(Graphics g, string str, string family, float sz, float x, float mid, Color tone,
                      float opacity, bool bold = false, float tracking = 0, float shadow = 1,
                      float maxWidth = 1720) {
        GraphicsPath p = Type(str, family, sz, bold, tracking);
        RectangleF bounds = p.GetBounds();
        float scale = Math.Min(1, maxWidth / bounds.Width);
        GraphicsState s = g.Save();
        g.TranslateTransform(x, mid - bounds.Height * scale / 2);
        g.ScaleTransform(scale, scale);
        if (shadow > 0) {
            g.TranslateTransform(1.3f, 3);
            using (Brush b = new SolidBrush(A(Ink, .49f * opacity * shadow))) g.FillPath(b, p);
            g.TranslateTransform(-1.3f, -3);
        }
        using (Brush b = new SolidBrush(A(tone, opacity))) g.FillPath(b, p);
        g.Restore(s);
        return bounds.Width * scale;
    }

    static void FilmWash(Graphics g, bool left, float weight) {
        Rectangle rect = left ? new Rectangle(-2, -2, 1260, H + 4) : new Rectangle(-2, H - 463, W + 4, 465);
        using (LinearGradientBrush grad =
                   new LinearGradientBrush(rect, A(Ink, weight), A(Ink, 0), left ? 0f : 270f)) {
            Blend b = new Blend(5);
            b.Factors = new float[] { 0, .14f, .43f, .87f, 1 };
            b.Positions = new float[] { 0, .23f, .53f, .84f, 1 };
            grad.Blend = b;
            g.FillRectangle(grad, rect);
        }
    }

    static void Compass(Graphics g, float x, float y, float radius, float opacity, float angle, float reveal) {
        GraphicsState saved = g.Save();
        g.TranslateTransform(x, y);
        g.ScaleTransform(radius / 40, radius / 40);
        using (Pen p = new Pen(A(White, opacity * .84f), 1.75f)) {
            if (reveal > 0)
                g.DrawArc(p, -38, -38, 76, 76, -90, 360 * reveal);
            for (int i = 0; i < 16; i++)
                if (reveal > i / 16f) {
                    float l = i % 4 == 0 ? 26.5f : 33.5f;
                    g.DrawLine(p, l, 0, 38, 0);
                    g.RotateTransform(22.5f);
                }
        }
        g.RotateTransform(angle);
        using (Brush a = new SolidBrush(A(Apricot, opacity))) using (Brush w =
                                                                         new SolidBrush(A(Mint, opacity))) {
            g.FillPolygon(a, new PointF[] { new PointF(0, -32), new PointF(7, 0), new PointF(-7, 0) });
            g.FillPolygon(w, new PointF[] { new PointF(0, 32), new PointF(7, 0), new PointF(-7, 0) });
            g.FillEllipse(w, -3, -3, 6, 6);
        }
        g.Restore(saved);
    }

    static void Note(Graphics g, int f, int start, int end, string label, string line, int mark) {
        float t = f - start, outgoing = S((end - f) / 13f), a = S(t / 13f) * outgoing;
        float r = Reveal(t / 29f), x = 114, y = 906 + 21 * (1 - r);
        FilmWash(g, false, .76f * a);
        Compass(g, x + 18, y - 71, 19, a, -23 + 63 * r + 9 * Sin(t * .063 + mark), r);
        Stroke(g, A(Apricot, a), 2.6f, x + 54, y - 71, x + 54 + 67 * r, y - 71);
        Text(g, label, "Microsoft YaHei", 31, x + 136, y - 71, Mint, a, true, 4);
        Text(g, line, "STKaiti", 69, x, y + 9, White, S((t - 5) / 14f) * outgoing, false, 2, 1, 1320);
    }

    static void Free(Graphics g, int f) {
        float t = f - 1710, r = Reveal(t / 21f), a = S(t / 10f) * S((2160 - f) / 11f);
        GraphicsState saved = g.Save();
        g.TranslateTransform(89 - 22 * (1 - r), 76);
        using (Brush wash = new SolidBrush(A(Ink, .80f * a))) using (GraphicsPath tag = new GraphicsPath()) {
            tag.AddArc(-31, -34, 68, 68, 90, 180);
            tag.AddLine(3, -34, 220, -34);
            tag.AddLine(220, -34, 202, 34);
            tag.CloseFigure();
            g.FillPath(wash, tag);
        }
        Stroke(g, A(Apricot, a), 4, 231, -32, 214, 32);
        Compass(g, 6, 0, 23, a, 44 + 13 * Sin(.05f * t), r);
        Text(g, "自由漫游", "Microsoft YaHei", 29, 46, 0, White, a, true, 4);
        g.Restore(saved);
    }

    static void Title(Graphics g, int f) {
        float t = f - 2580, a = S(t / 15f), e = Reveal(t / 28f), rise = 26 * (1 - e);
        FilmWash(g, true, .71f * (1f - .61f * S((t - 13) / 30f)) * (.52f + .48f * a));
        float x = 153;
        Compass(g, x + 31, 261 + rise, 33, a, -125 + 164 * e + 7 * Sin(.06f * t), e);
        Text(g, "南京信息工程大学", "Microsoft YaHei", 32, x + 95, 261 + rise, White, a, true, 10, .52f);
        float b = S((t - 3) / 13f);
        float titleY = 403 + rise;
        Text(g, "宁六路", "Microsoft YaHei", 111, x + 2, titleY, White, b, true, 15, .52f);
        float d = S((t - 6) / 14f), settle = Reveal((t - 6) / 26f);
        float n = Text(g, "219", "Bahnschrift", 292, x - 1, 603 + rise + (1 - settle) * 16, Apricot, d, true, 0,
                       .46f);
        Text(g, "号", "Microsoft YaHei", 87, x + n + 24, 661 + rise, White, d, true, 0, .46f);
        float last = S((t - 13) / 14f);
        Stroke(g, A(White, .76f * last), 2, x, 767, x + 576 * Reveal((t - 13) / 24f), 767);
        Text(g, "给明天的风", "STXingkai", 64, x, 840, White, last, false, 3, .49f);
        Text(g, "v1.0.1", "Bahnschrift", 35, x + 465, 847, Mint, last, true, 0, .58f);
        Text(g, "校园开放世界", "Microsoft YaHei", 24, x + 1, 930, White, last, false, 4, .66f);
        Stroke(g, A(Mint, .9f * last), 2, x + 206, 923, x + 267, 923);
        Text(g, "Windows   /   GitHub", "Bahnschrift", 25, x + 293, 930, White, last, false, 0, .65f);
        Text(g, "© OpenStreetMap contributors    ·    openstreetmap.org/copyright", "Segoe UI", 21, x + 1, 1012,
             White, .86f * last, false, 0, .85f, 652);
    }

    static void Draw(Graphics g, int f) {
        if (f >= 6 && f < 118)
            Note(g, f, 6, 118, "九月的南京", "报到那天，风从哪边吹来？", 0);
        if (f >= 454 && f < 599)
            Note(g, f, 454, 599, "室友消息", "气象楼前见，就差你了。", 1);
        if (f >= 727 && f < 900)
            Note(g, f, 727, 900, "第一晚", "要不咱们办份小报？首期就印四张。", 2);
        if (f >= 1710 && f < 2160)
            Free(g, f);
        if (f >= 2164 && f < 2309)
            Note(g, f, 2164, 2309, "合影题字", "把天留在上面。", 3);
        if (f >= 2580)
            Title(g, f);
    }

    static bool Active(int f) {
        return (f >= 6 && f < 118) || (f >= 454 && f < 599) || (f >= 727 && f < 900) ||
               (f >= 1710 && f < 2160) || (f >= 2164 && f < 2309) || f >= 2580;
    }

    static void Main(string[] args) {
        CultureInfo.CurrentCulture = CultureInfo.InvariantCulture;
        if (args.Length < 1)
            throw new ArgumentException("Provide a new output directory and optional frame ids");
        string folder = Path.GetFullPath(args[0]);
        if (Directory.Exists(folder))
            throw new IOException("Use a fresh output directory");
        Directory.CreateDirectory(folder);
        List<int> frames = new List<int>();
        if (args.Length > 1)
            for (int i = 1; i < args.Length; i++)
                frames.Add(Int32.Parse(args[i]));
        else
            for (int i = 0; i < 2700; i++)
                frames.Add(i);
        using (Bitmap bitmap = new Bitmap(W, H, PixelFormat.Format32bppArgb)) {
            string empty = null;
            foreach (int f in frames) {
                if (f < 0 || f >= 2700)
                    throw new ArgumentException("Frame out of range");
                string file = Path.Combine(folder, "plate_" + f.ToString("D5") + ".png");
                if (!Active(f) && empty != null) {
                    File.Copy(empty, file, false);
                    continue;
                }
                using (Graphics g = Graphics.FromImage(bitmap)) {
                    g.Clear(Color.Transparent);
                    g.SmoothingMode = SmoothingMode.AntiAlias;
                    g.PixelOffsetMode = PixelOffsetMode.Half;
                    g.CompositingQuality = CompositingQuality.HighQuality;
                    Draw(g, f);
                }
                bitmap.Save(file, ImageFormat.Png);
                if (!Active(f))
                    empty = file;
            }
        }
        foreach (GraphicsPath p in cache.Values)
            p.Dispose();
        Console.WriteLine("Rendered {0} title plates.", frames.Count);
    }
}
