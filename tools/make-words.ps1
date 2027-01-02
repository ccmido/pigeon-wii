# Draws everything the game says into pictures, because the Wii cannot join
# Arabic letters by itself. Windows only; the results are in the repository, so
# building the game does not need this.
#   in:  tools/words.txt
#   out: data/words.png, source/words.c, source/words.h, data/font.png
param([string]$Font = 'Segoe UI', [string]$Latin = 'Consolas')
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System; using System.Collections.Generic; using System.Drawing;
using System.Drawing.Drawing2D; using System.Drawing.Imaging;
using System.Drawing.Text; using System.IO; using System.Text;
public static class Words {
    const int W = 1024, LINE = 40, GAP = 4, MOST = 536;  // MOST: widest line
    const int DISC = 48;
    static Bitmap atlas; static Graphics g; static int px, py;
    static StringFormat Format(bool rtl) {
        var f = new StringFormat(StringFormat.GenericTypographic);
        f.FormatFlags |= StringFormatFlags.NoWrap | StringFormatFlags.NoClip;
        if (rtl) f.FormatFlags |= StringFormatFlags.DirectionRightToLeft;
        return f;
    }
    static Font Load(string name, float size) {
        var f = new Font(name, size, FontStyle.Bold, GraphicsUnit.Pixel);
        if (f.Name != name) throw new Exception("no font " + name);
        return f;
    }
    // Draws one piece of text and returns where it is in the atlas.
    static Rectangle Piece(string s, Font font, bool rtl) {
        using (var b = new Bitmap(1200, LINE)) using (var d = Graphics.FromImage(b)) {
            d.TextRenderingHint = TextRenderingHint.AntiAlias;
            d.DrawString(s, font, Brushes.White, new RectangleF(100, 0, 1000, LINE),
                         Format(rtl));
            int x0 = 1200, x1 = -1;
            for (int x = 0; x < 1200; x++) for (int y = 0; y < LINE; y++)
                if (b.GetPixel(x, y).A > 0) {
                    x0 = Math.Min(x0, x); x1 = x;
                    if (y == 0 || y == LINE - 1) throw new Exception("too tall: " + s);
                }
            int w = x1 - x0 + 1;
            if (px + w + GAP > W) { px = GAP; py += LINE + GAP; }
            var r = new Rectangle(px, py, w, LINE);
            g.DrawImage(b, r, new Rectangle(x0, 0, w, LINE), GraphicsUnit.Pixel);
            px += w + GAP;
            return r;
        }
    }
    // Clear pixels must be white too, or the letters get a dark edge.
    static void Save(Bitmap b, int h, string path) {
        using (var o = new Bitmap(b.Width, h, PixelFormat.Format32bppArgb)) {
            for (int y = 0; y < h; y++) for (int x = 0; x < b.Width; x++)
                o.SetPixel(x, y, Color.FromArgb(b.GetPixel(x, y).A, 255, 255, 255));
            o.Save(path, ImageFormat.Png);
        }
    }
    static string Rect(Rectangle r) {
        return "{ " + r.X + ", " + r.Y + ", " + r.Width + " }";
    }
    public static void Make(string root, string fontName, string latin) {
        atlas = new Bitmap(W, 1024, PixelFormat.Format32bppArgb);
        g = Graphics.FromImage(atlas); g.CompositingMode = CompositingMode.SourceCopy;
        using (var d = Graphics.FromImage(atlas)) {
            d.SmoothingMode = SmoothingMode.AntiAlias;
            d.PixelOffsetMode = PixelOffsetMode.HighQuality;
            d.FillEllipse(Brushes.White, GAP, GAP, DISC, DISC);
        }
        px = GAP + DISC + GAP; py = GAP;
        var font = Load(fontName, 27);
        var digits = new List<string>(); int digitW = 0;
        for (int i = 0; i < 10; i++) {
            var r = Piece(i.ToString(), font, false);
            digits.Add(Rect(r)); digitW = Math.Max(digitW, r.Width);
        }
        px = GAP; py = GAP + DISC + GAP;
        var names = new List<string>(); var words = new List<string>();
        var lines = new List<string>(); var pieces = new List<string>();
        var drawn = new Dictionary<string, Rectangle>();
        foreach (var raw in File.ReadAllLines(root + "/tools/words.txt", Encoding.UTF8)) {
            if (raw.Trim() == "" || raw.StartsWith("#")) continue;
            int eq = raw.IndexOf('='); names.Add(raw.Substring(0, eq).Trim());
            int firstLine = lines.Count, numbers = 0;
            foreach (var l in raw.Substring(eq + 1).Split('|')) {
                int first = pieces.Count, width = 0;
                var parts = l.Trim().Split('%');
                for (int i = 0; i < parts.Length; i++) {
                    if (i > 0) { pieces.Add("{ 0, 0, 0 }"); numbers++; width += 3 * digitW + 20; }
                    string s = parts[i].Trim();
                    if (s == "") continue;
                    if (!drawn.ContainsKey(s)) drawn[s] = Piece(s, font, true);
                    pieces.Add(Rect(drawn[s])); width += drawn[s].Width;
                }
                if (width > MOST) throw new Exception("too wide, " + width + ": " + l);
                lines.Add("{ " + first + ", " + (pieces.Count - first) + " }");
            }
            if (numbers > 2) throw new Exception("more than 2 numbers");
            words.Add("{ " + firstLine + ", " + (lines.Count - firstLine) + ", " + numbers + " }");
        }
        int h = (py + LINE + GAP + 3) / 4 * 4;
        Save(atlas, h, root + "/data/words.png");
        string n = "/* Made by tools/make-words.ps1 from tools/words.txt. Do not edit. */\n";
        var o = new StringBuilder(n + "#ifndef WORDS_H\n#define WORDS_H\n\n#include <stdint.h>\n\n");
        o.Append("#define WORDS_LIST(X) \\\n    X(" + string.Join(") \\\n    X(", names) + ")\n\n");
        o.Append("#define WORDS_ID(name) WORDS_##name,\ntypedef enum { WORDS_LIST(WORDS_ID) WORDS_COUNT } words_t;\n#undef WORDS_ID\n\n");
        o.Append("#define WORDS_NUMBERS 2     /* the most in one message */\n");
        o.Append("#define WORDS_LINE_H  " + LINE + "\n#define WORDS_DIGIT_W " + digitW + "\n");
        o.Append("#define WORDS_DISC_AT " + GAP + "     /* a white disc, for round corners */\n#define WORDS_DISC_W  " + DISC + "\n\n");
        o.Append("typedef struct { int16_t x, y, w; } words_piece_t;    /* w 0: a number */\n");
        o.Append("typedef struct { int16_t first, count; } words_line_t;  /* right to left */\n");
        o.Append("typedef struct { int16_t first, count, numbers; } words_message_t;\n\n");
        o.Append("extern const words_piece_t   WORDS_PIECES[], WORDS_DIGITS[10];\nextern const words_line_t    WORDS_LINES[];\nextern const words_message_t WORDS_MESSAGES[WORDS_COUNT];\n\n#endif\n");
        File.WriteAllText(root + "/source/words.h", o.ToString());
        string sep = ",\n    ";
        File.WriteAllText(root + "/source/words.c", n + "#include \"words.h\"\n\n"
            + "const words_piece_t WORDS_DIGITS[10] = {\n    " + string.Join(sep, digits) + "\n};\n\n"
            + "const words_piece_t WORDS_PIECES[] = {\n    " + string.Join(sep, pieces) + "\n};\n\n"
            + "const words_line_t WORDS_LINES[] = {\n    " + string.Join(sep, lines) + "\n};\n\n"
            + "const words_message_t WORDS_MESSAGES[WORDS_COUNT] = {\n    " + string.Join(sep, words) + "\n};\n");
        Console.WriteLine("words.png " + W + " x " + h + ", " + names.Count + " messages");

        // the Latin font of the calibration screen: 16 x 16 cells from space on
        using (var f = new Bitmap(320, 80, PixelFormat.Format32bppArgb))
        using (var d = Graphics.FromImage(f)) using (var lf = Load(latin, 17)) {
            d.TextRenderingHint = TextRenderingHint.AntiAlias;
            var c = Format(false); c.Alignment = StringAlignment.Center;
            for (int i = 0; i < 95; i++) {
                var cell = new Rectangle(i % 20 * 16, i / 20 * 16, 16, 16);
                d.SetClip(cell);
                d.DrawString(((char)(32 + i)).ToString(), lf, Brushes.White,
                             new RectangleF(cell.X - 8, cell.Y - 2, 32, 30), c);
            }
            Save(f, 80, root + "/data/font.png");
        }
    }
}
'@
[Words]::Make($root, $Font, $Latin)
