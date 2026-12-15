using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;

// 油絵風の果物の絵を作る（下絵 → 筆のストローク → 絵の具の凹凸とキャンバス）
public static class OilFruit
{
    const int N = 512;

    // ---------------- 乱数とノイズ ----------------
    static Random rng;
    static double Rand() { return rng.NextDouble(); }
    static double Rand(double a, double b) { return a + (b - a) * rng.NextDouble(); }

    static double Hash(int x, int y, int seed)
    {
        unchecked
        {
            int h = x * 374761393 + y * 668265263 + seed * 2147483647;
            h = (h ^ (h >> 13)) * 1274126177;
            h ^= h >> 16;
            return (h & 0x7fffffff) / (double)0x7fffffff;
        }
    }
    static double Smooth(double t) { return t * t * (3 - 2 * t); }
    static double ValueNoise(double x, double y, int seed)
    {
        int xi = (int)Math.Floor(x), yi = (int)Math.Floor(y);
        double fx = Smooth(x - xi), fy = Smooth(y - yi);
        double a = Hash(xi, yi, seed), b = Hash(xi + 1, yi, seed), c = Hash(xi, yi + 1, seed), d = Hash(xi + 1, yi + 1, seed);
        return (a + (b - a) * fx) + ((c + (d - c) * fx) - (a + (b - a) * fx)) * fy;
    }
    static double Fbm(double x, double y, int seed)
    {
        double s = 0, amp = 0.5, f = 1;
        for (int i = 0; i < 5; i++) { s += amp * ValueNoise(x * f, y * f, seed + i * 17); f *= 2; amp *= 0.5; }
        return s;
    }

    // ---------------- 色 ----------------
    struct C3 { public double r, g, b; public C3(double r, double g, double b) { this.r = r; this.g = g; this.b = b; } }
    static C3 Lerp(C3 a, C3 b, double t) { return new C3(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t); }
    static C3 Mul(C3 a, double k) { return new C3(a.r * k, a.g * k, a.b * k); }
    static C3 Add(C3 a, C3 b) { return new C3(a.r + b.r, a.g + b.g, a.b + b.b); }
    static C3 Hex(int rgb) { return new C3(((rgb >> 16) & 255) / 255.0, ((rgb >> 8) & 255) / 255.0, (rgb & 255) / 255.0); }
    static double Clamp01(double v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
    static double Luma(C3 c) { return 0.299 * c.r + 0.587 * c.g + 0.114 * c.b; }

    // ---------------- 距離関数（負なら中） ----------------
    static double Circle(double x, double y, double cx, double cy, double r) { return Math.Sqrt((x - cx) * (x - cx) + (y - cy) * (y - cy)) - r; }
    static double SmoothMin(double a, double b, double k)
    {
        double h = Clamp01(0.5 + 0.5 * (b - a) / k);
        return b + (a - b) * h - k * h * (1 - h);
    }
    // 線分（太さ r）
    static double Segment(double x, double y, double ax, double ay, double bx, double by, double r)
    {
        double px = x - ax, py = y - ay, dx = bx - ax, dy = by - ay;
        double t = Clamp01((px * dx + py * dy) / (dx * dx + dy * dy));
        double qx = px - dx * t, qy = py - dy * t;
        return Math.Sqrt(qx * qx + qy * qy) - r;
    }

    // ---------------- 下絵 ----------------
    // 1 ピクセルの情報：色・高さ（立体感用）・果物の中か
    class Layer { public C3[] color = new C3[N * N]; }

    static readonly double LX = -0.55, LY = -0.62, LZ = 0.56; // 光（左上の手前から）

    // 高さの場から陰影をつける（高さが大きいほど手前に出ている）
    static C3 Shade(C3 baseColor, double[] h, int x, int y, double spec, double specPow)
    {
        int x0 = Math.Max(0, x - 1), x1 = Math.Min(N - 1, x + 1), y0 = Math.Max(0, y - 1), y1 = Math.Min(N - 1, y + 1);
        double dx = (h[y * N + x1] - h[y * N + x0]) * 0.5, dy = (h[y1 * N + x] - h[y0 * N + x]) * 0.5;
        double nx = -dx * 3.0, ny = -dy * 3.0, nz = 1.0;
        double len = Math.Sqrt(nx * nx + ny * ny + nz * nz); nx /= len; ny /= len; nz /= len;
        double ll = Math.Sqrt(LX * LX + LY * LY + LZ * LZ);
        double ndl = (nx * LX + ny * LY + nz * LZ) / ll;
        double diff = 0.32 + 0.78 * Math.Max(0, ndl);
        // 反射（視線は正面）
        double hx = LX / ll, hy = LY / ll, hz = LZ / ll + 1; double hl = Math.Sqrt(hx * hx + hy * hy + hz * hz);
        double ndh = Math.Max(0, (nx * hx + ny * hy + nz * hz) / hl);
        double s = spec * Math.Pow(ndh, specPow);
        // 影の側を少し寒色に（油絵らしく）
        C3 c = Mul(baseColor, diff);
        c = Lerp(c, Mul(new C3(0.18, 0.16, 0.30), Luma(c) + 0.15), 0.18 * (1 - Clamp01(ndl + 0.3)));
        return Add(c, new C3(s, s * 0.97, s * 0.9));
    }

    static void Background(Layer L, C3 a, C3 b, int seed)
    {
        for (int y = 0; y < N; y++)
            for (int x = 0; x < N; x++)
            {
                double u = x / (double)N, v = y / (double)N;
                double n = Fbm(u * 3, v * 3, seed);
                C3 c = Lerp(a, b, Clamp01(0.25 + 0.9 * n - 0.3 * v));
                // 四隅を暗く
                double dx = u - 0.5, dy = v - 0.48; double vig = 1 - 0.75 * (dx * dx + dy * dy) * 2.2;
                L.color[y * N + x] = Mul(c, Clamp01(vig));
            }
    }

    // 卓の上の影（果物の下に落ちる）
    static void CastShadow(Layer L, Func<double, double, double> sdf, double ox, double oy, double strength)
    {
        for (int y = 0; y < N; y++)
            for (int x = 0; x < N; x++)
            {
                double d = sdf(x - ox, y - oy);
                double k = Clamp01(1 - (d + 10) / 40.0) * strength;
                if (k > 0) L.color[y * N + x] = Mul(L.color[y * N + x], 1 - k);
            }
    }

    // 形（sdf）の中を、高さの場で陰影をつけて塗る
    static void PaintShape(Layer L, Func<double, double, double> sdf, Func<double, double, double, C3> colorAt, double thickness, double spec, double specPow)
    {
        double[] h = new double[N * N];
        double[] d = new double[N * N];
        for (int y = 0; y < N; y++)
            for (int x = 0; x < N; x++)
            {
                double dd = sdf(x, y); d[y * N + x] = dd;
                double t = Clamp01(-dd / thickness);
                h[y * N + x] = Math.Sqrt(1 - (1 - t) * (1 - t)) * thickness * 0.35;
            }
        for (int y = 0; y < N; y++)
            for (int x = 0; x < N; x++)
            {
                double dd = d[y * N + x];
                if (dd > 1.5) continue;
                C3 c = Shade(colorAt(x, y, dd), h, x, y, spec, specPow);
                double a = Clamp01(1.5 - dd); // 縁はなじませる
                L.color[y * N + x] = Lerp(L.color[y * N + x], c, a);
            }
    }

    // ---------------- 果物ごとの下絵 ----------------
    static Layer Apple(int seed)
    {
        var L = new Layer();
        Background(L, Hex(0x2B3A45), Hex(0x6B5A3E), seed);
        double cx = 256, cy = 282;
        Func<double, double, double> body = (x, y) =>
        {
            // 横に少し広い丸。上をなめらかに削ってくぼみにする（smooth max = -smoothmin(-a, b)）
            double ex = (x - cx) * 0.9, ey = (y - cy) * 1.02;
            double d = Math.Sqrt(ex * ex + ey * ey) - 140;
            d = d + 10 * Math.Max(0, (y - cy) / 140.0) * Math.Max(0, (y - cy) / 140.0); // 下を少しすぼめる
            double dimple = -Circle(x, y, cx, cy - 165, 38);
            d = -SmoothMin(-d, -dimple, 34);
            return d;
        };
        CastShadow(L, body, 18, 30, 0.55);
        PaintShape(L, body, (x, y, dd) =>
        {
            double n = Fbm(x / 60.0, y / 16.0, seed + 3); // 縦すじ
            C3 red = Lerp(Hex(0xB3141B), Hex(0x7A0C14), Clamp01((y - 160) / 300.0));
            C3 c = Lerp(red, Hex(0xE0A23A), Clamp01((n - 0.55) * 2.2) * 0.55);
            c = Lerp(c, Hex(0xD9452B), Clamp01(Fbm(x / 90.0, y / 90.0, seed + 9) - 0.4) * 0.6);
            return c;
        }, 120, 0.55, 28);
        // 軸
        Func<double, double, double> stem = (x, y) => Segment(x, y, cx, cy - 115, cx + 16, cy - 200, 7);
        PaintShape(L, stem, (x, y, dd) => Hex(0x4A3020), 8, 0.1, 8);
        // 葉
        Func<double, double, double> leaf = (x, y) =>
        {
            double ux = x - (cx + 62), uy = y - (cy - 182);
            double a = -0.45; double rx = ux * Math.Cos(a) - uy * Math.Sin(a), ry = ux * Math.Sin(a) + uy * Math.Cos(a);
            return Math.Max(Circle(rx, ry, 0, 32, 52), Circle(rx, ry, 0, -32, 52));
        };
        PaintShape(L, leaf, (x, y, dd) => Lerp(Hex(0x2F6B2A), Hex(0x7FAF3A), Clamp01(Fbm(x / 30.0, y / 30.0, seed + 5))), 22, 0.25, 12);
        return L;
    }

    static Layer Banana(int seed)
    {
        var L = new Layer();
        Background(L, Hex(0x1F3B4A), Hex(0x4F6A6E), seed);
        // 三日月（大きい円から少しずらした円を引く）を、太さを両端で細くする
        Func<double, double, double> body = (x, y) =>
        {
            double outer = Circle(x, y, 250, 60, 300);
            double inner = Circle(x, y, 250, -40, 290);
            double d = Math.Max(outer, -inner);
            d = Math.Max(d, Math.Abs(x - 250) - 205 + Math.Max(0, (y - 360) * 0.0)); // 横の長さ
            // 両端を丸く細く
            double end = Math.Max(Circle(x, y, 250, 300, 225), Math.Abs(x - 250) - 215);
            return Math.Max(d, end);
        };
        CastShadow(L, body, 14, 26, 0.5);
        PaintShape(L, body, (x, y, dd) =>
        {
            double t = Math.Abs(x - 250) / 210.0;
            C3 c = Lerp(Hex(0xF2C230), Hex(0xE8A51C), Clamp01(Fbm(x / 40.0, y / 12.0, seed + 2) - 0.25));
            c = Lerp(c, Hex(0x9DB23A), Clamp01((t - 0.78) * 4) * 0.5);      // 端は青み
            c = Lerp(c, Hex(0x6A4A1C), Clamp01((Fbm(x / 9.0, y / 9.0, seed + 7) - 0.72) * 5) * 0.8); // 茶色の斑点
            return c;
        }, 70, 0.45, 20);
        // 軸（右上）
        Func<double, double, double> stem = (x, y) => Segment(x, y, 452, 250, 486, 206, 12);
        PaintShape(L, stem, (x, y, dd) => Hex(0x5A4A22), 12, 0.15, 8);
        Func<double, double, double> tip = (x, y) => Circle(x, y, 46, 246, 11);
        PaintShape(L, tip, (x, y, dd) => Hex(0x3A2A18), 10, 0.1, 8);
        return L;
    }

    static Layer Grape(int seed)
    {
        var L = new Layer();
        Background(L, Hex(0x5E5536), Hex(0x2E2A22), seed);
        // 房（上が広く下がすぼまる三角形に粒を並べる）
        var berries = new List<double[]>();
        var br = new Random(seed);
        int[] rows = { 5, 5, 4, 4, 3, 2, 1 };
        double r = 37; double top = 128;
        for (int i = 0; i < rows.Length; i++)
        {
            int n = rows[i]; double y = top + i * r * 1.45;
            for (int j = 0; j < n; j++)
            {
                double x = 256 + (j - (n - 1) * 0.5) * r * 1.72 + (br.NextDouble() - 0.5) * 12;
                berries.Add(new double[] { x, y + (br.NextDouble() - 0.5) * 10, r * (0.92 + br.NextDouble() * 0.14) });
            }
        }
        Func<double, double, double> cluster = (x, y) =>
        {
            double d = 1e9; foreach (var b in berries) d = Math.Min(d, Circle(x, y, b[0], b[1], b[2])); return d;
        };
        CastShadow(L, cluster, 16, 26, 0.55);
        // 奥の粒から順に塗る（重なりを出す）
        berries.Sort((a, b) => a[1].CompareTo(b[1]));
        int k = 0;
        foreach (var b in berries)
        {
            double bx = b[0], by = b[1], rr = b[2]; int kk = k++;
            Func<double, double, double> one = (x, y) => Circle(x, y, bx, by, rr);
            PaintShape(L, one, (x, y, dd) =>
            {
                C3 c = Lerp(Hex(0x4B1E5A), Hex(0x2A0F3A), Clamp01((y - by + rr) / (2 * rr)));
                c = Lerp(c, Hex(0x7A4C8F), Clamp01(Fbm(x / 20.0, y / 20.0, seed + kk) - 0.45) * 0.7); // 白い粉
                return c;
            }, rr, 0.7, 30);
        }
        // 軸
        Func<double, double, double> stem = (x, y) => SmoothMin(Segment(x, y, 256, 100, 262, 44, 8), Segment(x, y, 262, 54, 300, 36, 5), 6);
        PaintShape(L, stem, (x, y, dd) => Hex(0x5B4626), 8, 0.12, 8);
        return L;
    }

    static Layer Pear(int seed)
    {
        var L = new Layer();
        Background(L, Hex(0x4A2E3A), Hex(0x8A5A44), seed);
        double cx = 256;
        Func<double, double, double> body = (x, y) =>
        {
            double d1 = Circle(x, y, cx + 6, 348, 128);
            double d2 = Circle(x, y, cx - 4, 196, 72);
            return SmoothMin(d1, d2, 70);
        };
        CastShadow(L, body, 18, 28, 0.55);
        PaintShape(L, body, (x, y, dd) =>
        {
            C3 c = Lerp(Hex(0xB8C43A), Hex(0x86A52E), Clamp01((y - 150) / 350.0));
            c = Lerp(c, Hex(0xD9A33A), Clamp01(Fbm(x / 70.0, y / 70.0, seed + 4) - 0.45) * 0.9); // 赤み
            c = Lerp(c, Hex(0x5E5A22), Clamp01((Fbm(x / 6.0, y / 6.0, seed + 8) - 0.7) * 4) * 0.5); // 点々
            return c;
        }, 125, 0.4, 18);
        Func<double, double, double> stem = (x, y) => Segment(x, y, cx - 4, 130, cx + 14, 70, 7);
        PaintShape(L, stem, (x, y, dd) => Hex(0x4C3420), 8, 0.12, 8);
        return L;
    }

    // ---------------- 筆のストローク ----------------
    static C3 Sample(C3[] img, double x, double y)
    {
        int xi = (int)Math.Max(0, Math.Min(N - 1, x)), yi = (int)Math.Max(0, Math.Min(N - 1, y));
        return img[yi * N + xi];
    }

    static double[] Gradient(C3[] img, double blur)
    {
        // 輝度をぼかしてから勾配を取る（ストロークの向き用）
        double[] lum = new double[N * N];
        for (int i = 0; i < N * N; i++) lum[i] = Luma(img[i]);
        int rad = (int)blur;
        double[] tmp = new double[N * N], res = new double[N * N];
        for (int y = 0; y < N; y++) for (int x = 0; x < N; x++)
            { double s = 0; int c = 0; for (int k = -rad; k <= rad; k++) { int xx = x + k; if (xx < 0 || xx >= N) continue; s += lum[y * N + xx]; c++; } tmp[y * N + x] = s / c; }
        for (int y = 0; y < N; y++) for (int x = 0; x < N; x++)
            { double s = 0; int c = 0; for (int k = -rad; k <= rad; k++) { int yy = y + k; if (yy < 0 || yy >= N) continue; s += tmp[yy * N + x]; c++; } res[y * N + x] = s / c; }
        return res;
    }

    static void StrokeDir(double[] g, double x, double y, double prevX, double prevY, out double dx, out double dy)
    {
        int xi = (int)Math.Max(1, Math.Min(N - 2, x)), yi = (int)Math.Max(1, Math.Min(N - 2, y));
        double gx = g[yi * N + xi + 1] - g[yi * N + xi - 1], gy = g[(yi + 1) * N + xi] - g[(yi - 1) * N + xi];
        // 勾配に垂直（等高線に沿う）
        dx = -gy; dy = gx;
        double len = Math.Sqrt(dx * dx + dy * dy);
        if (len < 1e-5) { dx = prevX; dy = prevY; return; }
        dx /= len; dy /= len;
        if (dx * prevX + dy * prevY < 0) { dx = -dx; dy = -dy; } // 向きをそろえる
    }

    static Color ToColor(C3 c, int a)
    {
        return Color.FromArgb(a, (int)(Clamp01(c.r) * 255), (int)(Clamp01(c.g) * 255), (int)(Clamp01(c.b) * 255));
    }

    // 1 本のストローク（毛の筋を何本も並べる）。高さ用の絵にも同じ形で描く
    static void DrawStroke(Graphics gc, Graphics gh, List<PointF> path, double size, C3 color)
    {
        if (path.Count < 2) return;
        int bristles = Math.Max(3, (int)(size / 1.6));
        for (int b = 0; b < bristles; b++)
        {
            double off = (b / (double)(bristles - 1) - 0.5) * size;
            var pts = new PointF[path.Count];
            for (int i = 0; i < path.Count; i++)
            {
                int i0 = Math.Max(0, i - 1), i1 = Math.Min(path.Count - 1, i + 1);
                double tx = path[i1].X - path[i0].X, ty = path[i1].Y - path[i0].Y; double tl = Math.Sqrt(tx * tx + ty * ty) + 1e-6;
                double nx = -ty / tl, ny = tx / tl;
                pts[i] = new PointF((float)(path[i].X + nx * off), (float)(path[i].Y + ny * off));
            }
            double j = Rand(-0.06, 0.06);
            C3 c = new C3(color.r + j + Rand(-0.025, 0.025), color.g + j + Rand(-0.025, 0.025), color.b + j + Rand(-0.025, 0.025));
            float w = (float)Math.Max(1.2, size / bristles * 1.9);
            using (var pen = new Pen(ToColor(c, (int)Rand(170, 235)), w))
            {
                pen.StartCap = LineCap.Round; pen.EndCap = LineCap.Round; pen.LineJoin = LineJoin.Round;
                gc.DrawLines(pen, pts);
            }
            int hv = (int)Rand(60, 255);
            using (var pen = new Pen(Color.FromArgb(255, hv, hv, hv), w * 0.8f))
            {
                pen.StartCap = LineCap.Round; pen.EndCap = LineCap.Round; pen.LineJoin = LineJoin.Round;
                gh.DrawLines(pen, pts);
            }
        }
    }

    static C3[] ReadBitmap(Bitmap bmp)
    {
        var res = new C3[N * N];
        var data = bmp.LockBits(new Rectangle(0, 0, N, N), ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
        var buf = new byte[N * N * 4];
        System.Runtime.InteropServices.Marshal.Copy(data.Scan0, buf, 0, buf.Length);
        bmp.UnlockBits(data);
        for (int i = 0; i < N * N; i++) res[i] = new C3(buf[i * 4 + 2] / 255.0, buf[i * 4 + 1] / 255.0, buf[i * 4] / 255.0);
        return res;
    }

    public static void Render(string fruit, string outPath, int seed)
    {
        rng = new Random(seed);
        Layer reference;
        switch (fruit)
        {
            case "Apple": reference = Apple(seed); break;
            case "Banana": reference = Banana(seed); break;
            case "Grape": reference = Grape(seed); break;
            default: reference = Pear(seed); break;
        }
        C3[] refImg = reference.color;

        using (var canvas = new Bitmap(N, N, PixelFormat.Format32bppArgb))
        using (var height = new Bitmap(N, N, PixelFormat.Format32bppArgb))
        using (var gc = Graphics.FromImage(canvas))
        using (var gh = Graphics.FromImage(height))
        {
            gc.SmoothingMode = SmoothingMode.AntiAlias; gh.SmoothingMode = SmoothingMode.AntiAlias;
            // 下塗り（下絵を少しぼかした色で全体を塗る）
            gc.Clear(ToColor(Sample(refImg, 256, 256), 255));
            gh.Clear(Color.FromArgb(255, 20, 20, 20));

            double[] sizes = { 30, 16, 8, 4.5 };
            foreach (double size in sizes)
            {
                double[] grad = Gradient(refImg, Math.Max(2, size));
                C3[] current = ReadBitmap(canvas);
                int step = (int)Math.Max(2, size * 0.75);
                var points = new List<int[]>();
                for (int y = 0; y < N; y += step) for (int x = 0; x < N; x += step) points.Add(new[] { x, y });
                // 順番をばらばらに
                for (int i = points.Count - 1; i > 0; i--) { int j = rng.Next(i + 1); var t = points[i]; points[i] = points[j]; points[j] = t; }
                foreach (var p in points)
                {
                    double x = p[0] + Rand(0, step), y = p[1] + Rand(0, step);
                    C3 target = Sample(refImg, x, y), now = Sample(current, x, y);
                    double err = Math.Abs(target.r - now.r) + Math.Abs(target.g - now.g) + Math.Abs(target.b - now.b);
                    if (size < 30 && err < 0.06 + 0.02 * (size / 4)) continue; // 合っている所は細かい筆を置かない
                    var path = new List<PointF> { new PointF((float)x, (float)y) };
                    double dxp = Rand(-1, 1), dyp = Rand(-1, 1);
                    int maxLen = (int)Rand(3, 7);
                    for (int s = 0; s < maxLen; s++)
                    {
                        double dx, dy; StrokeDir(grad, x, y, dxp, dyp, out dx, out dy);
                        x += dx * size * 0.7; y += dy * size * 0.7; dxp = dx; dyp = dy;
                        C3 c2 = Sample(refImg, x, y);
                        if (Math.Abs(c2.r - target.r) + Math.Abs(c2.g - target.g) + Math.Abs(c2.b - target.b) > 0.22) break; // 色が変わったら止める
                        path.Add(new PointF((float)x, (float)y));
                    }
                    if (path.Count < 2) path.Add(new PointF(path[0].X + (float)(dxp * size * 0.5), path[0].Y + (float)(dyp * size * 0.5)));
                    DrawStroke(gc, gh, path, size, target);
                }
            }

            // ---- 絵の具の凹凸とキャンバスの布目 ----
            C3[] col = ReadBitmap(canvas);
            C3[] hgt = ReadBitmap(height);
            var outBmp = new Bitmap(N, N, PixelFormat.Format32bppArgb);
            var buf = new byte[N * N * 4];
            for (int y = 0; y < N; y++)
                for (int x = 0; x < N; x++)
                {
                    int x0 = Math.Max(0, x - 1), x1 = Math.Min(N - 1, x + 1), y0 = Math.Max(0, y - 1), y1 = Math.Min(N - 1, y + 1);
                    double hx = hgt[y * N + x1].r - hgt[y * N + x0].r, hy = hgt[y1 * N + x].r - hgt[y0 * N + x].r;
                    // 布目（細かい格子の凹凸）
                    double weave = 0.5 + 0.25 * Math.Sin(x * 1.9) * Math.Sin(y * 1.9) + 0.1 * (Hash(x, y, seed) - 0.5);
                    double shade = 1 + (-hx * 0.55 - hy * 0.65) * 0.5;           // 左上からの光
                    double thin = 1 - Clamp01(hgt[y * N + x].r * 1.6);              // 絵の具が薄い所ほど布目が出る
                    C3 c = Mul(col[y * N + x], shade * (1 - 0.12 * thin * (1 - weave)));
                    double gloss = Clamp01((-hx - hy) * 2.0 - 0.35) * 0.18;      // 盛り上がりのてかり
                    c = Add(c, new C3(gloss, gloss, gloss * 0.95));
                    int i = (y * N + x) * 4;
                    buf[i] = (byte)(Clamp01(c.b) * 255); buf[i + 1] = (byte)(Clamp01(c.g) * 255); buf[i + 2] = (byte)(Clamp01(c.r) * 255); buf[i + 3] = 255;
                }
            var data = outBmp.LockBits(new Rectangle(0, 0, N, N), ImageLockMode.WriteOnly, PixelFormat.Format32bppArgb);
            System.Runtime.InteropServices.Marshal.Copy(buf, 0, data.Scan0, buf.Length);
            outBmp.UnlockBits(data);
            outBmp.Save(outPath, ImageFormat.Png);
            outBmp.Dispose();
        }
    }
}
