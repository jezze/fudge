#include <fudge.h>
#include "html.h"
#include "css.h"
#include <font.h>
#include "font.h"
#include "layout.h"
#include "paint.h"

#define WHITE                           0xFFFFFFFF
#define PLACEHOLDER                     0xFFC0C0C0
#define CONTROLACCENT                   0xFF0075FF
#define CONTROLBORDER                   0xFF767676
#define CONTROLTRACK                    0xFFEFEFEF
#define CONTROLMETER                    0xFF107C10
#define SINES                           91
#define SHADOWTAPS                      5
#define RAMPSTEPS                       32
#define RAMPS                           ((CSS_STOPS - 1) * RAMPSTEPS)
#define LIMIT                           30000
#define INLINES                         16

static int sines[SINES] = {
    0, 17, 35, 52, 70, 87, 105, 122, 139, 156, 174, 191, 208, 225, 242, 259, 276, 292, 309, 326,
    342, 358, 375, 391, 407, 423, 438, 454, 469, 485, 500, 515, 530, 545, 559, 574, 588, 602, 616, 629,
    643, 656, 669, 682, 695, 707, 719, 731, 743, 755, 766, 777, 788, 799, 809, 819, 829, 839, 848, 857,
    866, 875, 883, 891, 899, 906, 914, 921, 927, 934, 940, 946, 951, 956, 961, 966, 970, 974, 978, 982,
    985, 988, 990, 993, 995, 996, 998, 999, 999, 1000, 1000
};

static unsigned int blend(unsigned int under, unsigned int color)
{

    unsigned int alpha = color >> 24;
    unsigned int inverse = 255 - alpha;
    unsigned int below = (under >> 24) * inverse / 255;
    unsigned int total = alpha + below;
    unsigned int r;
    unsigned int g;
    unsigned int b;

    if ((under >> 24) == 0xFF)
    {

        r = (((color >> 16) & 0xFF) * alpha + ((under >> 16) & 0xFF) * inverse) / 255;
        g = (((color >> 8) & 0xFF) * alpha + ((under >> 8) & 0xFF) * inverse) / 255;
        b = ((color & 0xFF) * alpha + (under & 0xFF) * inverse) / 255;

        return 0xFF000000 | (r << 16) | (g << 8) | b;

    }

    if (!total)
        return 0;

    r = (((color >> 16) & 0xFF) * alpha + ((under >> 16) & 0xFF) * below) / total;
    g = (((color >> 8) & 0xFF) * alpha + ((under >> 8) & 0xFF) * below) / total;
    b = ((color & 0xFF) * alpha + (under & 0xFF) * below) / total;

    return (total << 24) | (r << 16) | (g << 8) | b;

}

static unsigned int fade(unsigned int color, unsigned int opacity)
{

    return (opacity == 0xFF) ? color : ((((color >> 24) * opacity / 0xFF) << 24) | (color & 0xFFFFFF));

}

static void fill(struct paint_canvas *canvas, int x, int y, int w, int h, unsigned int color)
{

    int x0 = (x < canvas->clipleft) ? canvas->clipleft : x;
    int y0 = (y < canvas->cliptop) ? canvas->cliptop : y;
    int x1 = (x + w > canvas->clipright) ? canvas->clipright : x + w;
    int y1 = (y + h > canvas->clipbottom) ? canvas->clipbottom : y + h;
    unsigned int alpha = color >> 24;
    int i;
    int j;

    if (!alpha)
        return;

    for (j = y0; j < y1; j++)
    {

        unsigned int *row = canvas->pixels + (j - canvas->top) * canvas->width;

        for (i = x0; i < x1; i++)
            row[i] = (alpha == 0xFF) ? color : blend(row[i], color);

    }

}

static int root(int value);
static int paintlength(struct css_length *length, int base);

static int max(int a, int b)
{

    return (a > b) ? a : b;

}

static int min(int a, int b)
{

    return (a < b) ? a : b;

}

struct corners
{

    int rx[CSS_CORNERS];
    int ry[CSS_CORNERS];

};

struct insets
{

    int left;
    int right;

};

static int arcinset(int distance, int rx, int ry)
{

    int d;

    if (rx <= 0 || ry <= 0 || distance >= ry || distance < 0)
        return 0;

    d = ry * 2 - distance * 2 - 1;

    return rx - rx * root(ry * ry * 4 - d * d) / (ry * 2);

}

static struct insets rowinsets(struct corners *corners, int row, int height)
{

    struct insets insets;

    insets.left = max(arcinset(row, corners->rx[CSS_TOPLEFT], corners->ry[CSS_TOPLEFT]), arcinset(height - 1 - row, corners->rx[CSS_BOTTOMLEFT], corners->ry[CSS_BOTTOMLEFT]));
    insets.right = max(arcinset(row, corners->rx[CSS_TOPRIGHT], corners->ry[CSS_TOPRIGHT]), arcinset(height - 1 - row, corners->rx[CSS_BOTTOMRIGHT], corners->ry[CSS_BOTTOMRIGHT]));

    return insets;

}

static int fitscale(int scale, int side, int a, int b)
{

    return (a + b > side && a + b > 0 && side * 1000 / (a + b) < scale) ? side * 1000 / (a + b) : scale;

}

static struct corners getcorners(struct css_style *style, struct layout_box *box)
{

    struct corners corners;
    int scale = 1000;
    unsigned int i;

    for (i = 0; i < CSS_CORNERS; i++)
    {

        struct css_length *length = &style->radius[i];

        corners.rx[i] = (length->unit == CSS_UNIT_PERCENT) ? box->w * (length->value / 10) / 10000 : (length->unit == CSS_UNIT_PX) ? length->value : 0;
        corners.ry[i] = (length->unit == CSS_UNIT_PERCENT) ? box->h * (length->value / 10) / 10000 : corners.rx[i];
        corners.rx[i] = max(corners.rx[i], 0);
        corners.ry[i] = max(corners.ry[i], 0);

    }

    scale = fitscale(scale, box->w, corners.rx[CSS_TOPLEFT], corners.rx[CSS_TOPRIGHT]);
    scale = fitscale(scale, box->w, corners.rx[CSS_BOTTOMLEFT], corners.rx[CSS_BOTTOMRIGHT]);
    scale = fitscale(scale, box->h, corners.ry[CSS_TOPLEFT], corners.ry[CSS_BOTTOMLEFT]);
    scale = fitscale(scale, box->h, corners.ry[CSS_TOPRIGHT], corners.ry[CSS_BOTTOMRIGHT]);

    for (i = 0; i < CSS_CORNERS; i++)
    {

        corners.rx[i] = corners.rx[i] * scale / 1000;
        corners.ry[i] = corners.ry[i] * scale / 1000;

    }

    return corners;

}

static struct corners growcorners(struct corners *corners, int amount)
{

    struct corners grown;
    unsigned int i;

    for (i = 0; i < CSS_CORNERS; i++)
    {

        grown.rx[i] = (corners->rx[i]) ? max(corners->rx[i] + amount, 0) : 0;
        grown.ry[i] = (corners->ry[i]) ? max(corners->ry[i] + amount, 0) : 0;

    }

    return grown;

}

static unsigned int isrounded(struct corners *corners)
{

    return corners->rx[0] || corners->rx[1] || corners->rx[2] || corners->rx[3];

}

static int sine(int angle)
{

    angle %= 360;

    if (angle < 0)
        angle += 360;

    if (angle <= 90)
        return sines[angle];

    if (angle <= 180)
        return sines[180 - angle];

    if (angle <= 270)
        return -sines[angle - 180];

    return -sines[360 - angle];

}

static int root(int value)
{

    int result = 0;
    int bit = 1 << 30;

    if (value <= 0)
        return 0;

    while (bit > value)
        bit >>= 2;

    while (bit)
    {

        if (value >= result + bit)
        {

            value -= result + bit;
            result = (result >> 1) + bit;

        }

        else
        {

            result >>= 1;

        }

        bit >>= 2;

    }

    return result;

}

static unsigned int mixchannel(unsigned int a, unsigned int b, int shift, int t, int range)
{

    int ca = (a >> shift) & 0xFF;
    int cb = (b >> shift) & 0xFF;

    return (unsigned int)(ca + (cb - ca) * t / range) << shift;

}

struct shade
{

    struct css_gradient *gradient;
    unsigned int opacity;
    int sinus;
    int cosinus;
    int length;
    int cx;
    int cy;
    int rx;
    int ry;
    int positions[CSS_STOPS];
    unsigned int ramp[RAMPS];

};

static unsigned int stopcolor(struct shade *shade, int t)
{

    struct css_gradient *gradient = shade->gradient;
    int range = shade->positions[gradient->count - 1] - shade->positions[0];
    unsigned int i;

    if (gradient->repeating && range > 0)
        t = shade->positions[0] + ((t - shade->positions[0]) % range + range) % range;

    if (t <= shade->positions[0])
        return gradient->stops[0].color;

    for (i = 1; i < gradient->count; i++)
    {

        struct css_stop *a = &gradient->stops[i - 1];
        struct css_stop *b = &gradient->stops[i];

        if (t <= shade->positions[i])
        {

            int range = shade->positions[i] - shade->positions[i - 1];
            unsigned int ca = (a->color >> 24) ? a->color : (b->color & 0xFFFFFF);
            unsigned int cb = (b->color >> 24) ? b->color : (a->color & 0xFFFFFF);

            if (range <= 0)
                return b->color;

            t -= shade->positions[i - 1];

            if (gradient->space != CSS_SPACE_SRGB)
            {

                int scaled = t * (RAMPSTEPS - 1);
                unsigned int index = (i - 1) * RAMPSTEPS + scaled / range;

                if (scaled / range >= RAMPSTEPS - 1)
                    return shade->ramp[i * RAMPSTEPS - 1];

                ca = (shade->ramp[index] >> 24) ? shade->ramp[index] : (shade->ramp[index + 1] & 0xFFFFFF);
                cb = (shade->ramp[index + 1] >> 24) ? shade->ramp[index + 1] : (shade->ramp[index] & 0xFFFFFF);
                t = scaled % range;

            }

            return mixchannel(ca, cb, 24, t, range) | mixchannel(ca, cb, 16, t, range) | mixchannel(ca, cb, 8, t, range) | mixchannel(ca, cb, 0, t, range);

        }

    }

    return gradient->stops[gradient->count - 1].color;

}

static void spreadstops(struct shade *shade, int length)
{

    struct css_gradient *gradient = shade->gradient;
    unsigned int i;

    for (i = 0; i < gradient->count; i++)
        shade->positions[i] = (gradient->stops[i].pixels) ? ((length > 0) ? gradient->stops[i].position * 1000 / length : 0) : gradient->stops[i].position;

    if (shade->positions[0] < 0)
        shade->positions[0] = 0;

    if (shade->positions[gradient->count - 1] < 0)
        shade->positions[gradient->count - 1] = 1000;

    for (i = 1; i < gradient->count; i++)
    {

        if (shade->positions[i] < 0)
        {

            unsigned int next = i;

            while (shade->positions[next] < 0)
                next++;

            shade->positions[i] = shade->positions[i - 1] + (shade->positions[next] - shade->positions[i - 1]) / (int)(next - i + 1);

        }

        if (shade->positions[i] < shade->positions[i - 1])
            shade->positions[i] = shade->positions[i - 1];

    }

}

static void initshade(struct shade *shade, struct css_gradient *gradient, struct layout_box *box, unsigned int opacity)
{

    shade->gradient = gradient;
    shade->opacity = opacity;
    shade->sinus = sine(gradient->angle);
    shade->cosinus = sine(gradient->angle + 90);
    shade->length = (box->w * ((shade->sinus < 0) ? -shade->sinus : shade->sinus) + box->h * ((shade->cosinus < 0) ? -shade->cosinus : shade->cosinus)) / 1000;
    shade->cx = (gradient->radial || gradient->conic) ? box->x + box->w * gradient->x / 1000 : box->x + box->w / 2;
    shade->cy = (gradient->radial || gradient->conic) ? box->y + box->h * gradient->y / 1000 : box->y + box->h / 2;
    shade->rx = box->w * gradient->width / 1000;
    shade->ry = box->h * gradient->height / 1000;

    spreadstops(shade, (gradient->conic) ? 1000 : (gradient->radial) ? shade->rx : shade->length);

    if (gradient->space != CSS_SPACE_SRGB)
    {

        unsigned int i;
        unsigned int k;

        for (i = 1; i < gradient->count; i++)
        {

            for (k = 0; k < RAMPSTEPS; k++)
                shade->ramp[(i - 1) * RAMPSTEPS + k] = css_mixcolors(gradient->stops[i - 1].color, gradient->stops[i].color, 1000 - k * 1000 / (RAMPSTEPS - 1), gradient->space);

        }

    }

}

static int arctangent(int y, int x)
{

    int ratio = y * 1000 / x;

    return 45 * ratio + 156 * ratio / 10 * (1000 - ratio) / 1000;

}

static int conicangle(int dx, int dy)
{

    int ax = (dx < 0) ? -dx : dx;
    int ay = (dy < 0) ? -dy : dy;
    int angle;

    if (!ax && !ay)
        return 0;

    angle = (ax <= ay) ? arctangent(ax, ay) : 90000 - arctangent(ay, ax);

    if (dx >= 0 && dy < 0)
        return angle;

    if (dx >= 0)
        return 180000 - angle;

    if (dy >= 0)
        return 180000 + angle;

    return 360000 - angle;

}

static unsigned int shadeat(struct shade *shade, int i, int j)
{

    int t;

    if (shade->gradient->conic)
    {

        t = (conicangle(i - shade->cx, j - shade->cy) - shade->gradient->angle * 1000 + 360000) % 360000 / 360;

    }

    else if (shade->gradient->radial)
    {

        int dx = (shade->rx > 0) ? (i - shade->cx) * 1000 / shade->rx : 0;
        int dy = (shade->ry > 0) ? (j - shade->cy) * 1000 / shade->ry : 0;

        dx = (dx > LIMIT) ? LIMIT : (dx < -LIMIT) ? -LIMIT : dx;
        dy = (dy > LIMIT) ? LIMIT : (dy < -LIMIT) ? -LIMIT : dy;

        t = root(dx * dx + dy * dy);

    }

    else
    {

        t = (shade->length > 0) ? ((i - shade->cx) * shade->sinus - (j - shade->cy) * shade->cosinus) / shade->length + 500 : 500;

    }

    return fade(stopcolor(shade, t), shade->opacity);

}

static void paintgradient(struct paint_canvas *canvas, struct css_gradient *gradient, struct layout_box *box, struct corners *corners, unsigned int opacity)
{

    int x0 = (box->x < canvas->clipleft) ? canvas->clipleft : box->x;
    int y0 = (box->y < canvas->cliptop) ? canvas->cliptop : box->y;
    int x1 = (box->x + box->w > canvas->clipright) ? canvas->clipright : box->x + box->w;
    int y1 = (box->y + box->h > canvas->clipbottom) ? canvas->clipbottom : box->y + box->h;
    struct shade shade;
    int i;
    int j;

    if (box->w <= 0 || box->h <= 0)
        return;

    initshade(&shade, gradient, box, opacity);

    for (j = y0; j < y1; j++)
    {

        unsigned int *row = canvas->pixels + (j - canvas->top) * canvas->width;
        struct insets insets = rowinsets(corners, j - box->y, box->h);
        int start = (box->x + insets.left > x0) ? box->x + insets.left : x0;
        int end = (box->x + box->w - insets.right < x1) ? box->x + box->w - insets.right : x1;

        for (i = start; i < end; i++)
        {

            unsigned int color = shadeat(&shade, i, j);

            if ((color >> 24) == 0xFF)
                row[i] = color;
            else if (color >> 24)
                row[i] = blend(row[i], color);

        }

    }

}

static unsigned int ismitred(struct css_style *style)
{

    unsigned int side;

    for (side = 0; side < CSS_SIDES; side++)
    {

        unsigned int next = (side + 1) % CSS_SIDES;

        if (style->borderwidth[side] && style->borderwidth[next] && style->bordercolor[side] != style->bordercolor[next])
            return 1;

    }

    return 0;

}

static void paintmitred(struct paint_canvas *canvas, struct layout_box *box, struct css_style *style)
{

    int bt = style->borderwidth[CSS_TOP];
    int bb = style->borderwidth[CSS_BOTTOM];
    int bl = style->borderwidth[CSS_LEFT];
    int br = style->borderwidth[CSS_RIGHT];
    unsigned int top = fade(style->bordercolor[CSS_TOP], style->opacity);
    unsigned int bottom = fade(style->bordercolor[CSS_BOTTOM], style->opacity);
    unsigned int left = fade(style->bordercolor[CSS_LEFT], style->opacity);
    unsigned int right = fade(style->bordercolor[CSS_RIGHT], style->opacity);
    int j;

    for (j = 0; j < box->h; j++)
    {

        int y = box->y + j;

        if (j < bt || j >= box->h - bb)
        {

            unsigned int band = (j < bt);
            int depth = (band) ? j * 2 + 1 : (box->h - 1 - j) * 2 + 1;
            int width = (band) ? bt * 2 : bb * 2;
            int xl = bl * depth / width;
            int xr = br * depth / width;

            fill(canvas, box->x, y, xl, 1, left);
            fill(canvas, box->x + xl, y, box->w - xl - xr, 1, (band) ? top : bottom);
            fill(canvas, box->x + box->w - xr, y, xr, 1, right);

        }

        else
        {

            fill(canvas, box->x, y, bl, 1, left);
            fill(canvas, box->x + box->w - br, y, br, 1, right);

        }

    }

}

static int shadowramp(int depth, int blur)
{

    int value;

    if (!blur)
        return (depth >= 0) ? 0xFF : 0;

    value = (depth * 2 + 1 + blur * 2) * 0xFF / (blur * 4);

    return (value < 0) ? 0 : (value > 0xFF) ? 0xFF : value;

}

static void paintshadow(struct paint_canvas *canvas, struct layout_box *box, struct css_style *style)
{

    unsigned int color = fade(style->shadow, style->opacity);
    int blur = style->shadowblur;
    struct corners corners = getcorners(style, box);
    struct corners outer = growcorners(&corners, style->shadowspread);
    int left = box->x + style->shadowx - style->shadowspread;
    int top = box->y + style->shadowy - style->shadowspread;
    int right = box->x + box->w + style->shadowx + style->shadowspread;
    int bottom = box->y + box->h + style->shadowy + style->shadowspread;
    int x0 = (left - blur < canvas->clipleft) ? canvas->clipleft : left - blur;
    int y0 = (top - blur < canvas->cliptop) ? canvas->cliptop : top - blur;
    int x1 = (right + blur > canvas->clipright) ? canvas->clipright : right + blur;
    int y1 = (bottom + blur > canvas->clipbottom) ? canvas->clipbottom : bottom + blur;
    int i;
    int j;

    if (!(color >> 24) || right <= left || bottom <= top)
        return;

    for (j = y0; j < y1; j++)
    {

        unsigned int *row = canvas->pixels + (j - canvas->top) * canvas->width;
        int vertical = shadowramp(j - top, blur) * shadowramp(bottom - 1 - j, blur) / 0xFF;
        unsigned int inside = j >= box->y && j < box->y + box->h;
        struct insets inset = rowinsets(&corners, j - box->y, box->h);
        int edge = (j < top) ? 0 : (j >= bottom) ? bottom - top - 1 : j - top;
        struct insets round = rowinsets(&outer, edge, bottom - top);

        if (!vertical)
            continue;

        for (i = x0; i < x1; i++)
        {

            unsigned int alpha;

            if (inside && i >= box->x + inset.left && i < box->x + box->w - inset.right)
                continue;

            alpha = (color >> 24) * (vertical * shadowramp(i - left - round.left, blur) / 0xFF * shadowramp(right - round.right - 1 - i, blur) / 0xFF) / 0xFF;

            if (alpha)
                row[i] = blend(row[i], (alpha << 24) | (color & 0xFFFFFF));

        }

    }

}

static void paintinset(struct paint_canvas *canvas, struct layout_box *box, struct css_style *style)
{

    unsigned int color = fade(style->insetshadow, style->opacity);
    int left = box->x + style->borderwidth[CSS_LEFT];
    int top = box->y + style->borderwidth[CSS_TOP];
    int right = box->x + box->w - style->borderwidth[CSS_RIGHT];
    int bottom = box->y + box->h - style->borderwidth[CSS_BOTTOM];
    int holeleft = min(max(left + style->insetx + style->insetspread, left), right);
    int holetop = min(max(top + style->insety + style->insetspread, top), bottom);
    int holeright = max(min(right + style->insetx - style->insetspread, right), holeleft);
    int holebottom = max(min(bottom + style->insety - style->insetspread, bottom), holetop);

    fill(canvas, left, top, right - left, holetop - top, color);
    fill(canvas, left, holebottom, right - left, bottom - holebottom, color);
    fill(canvas, left, holetop, holeleft - left, holebottom - holetop, color);
    fill(canvas, holeright, holetop, right - holeright, holebottom - holetop, color);

}

static void fitpicture(struct layout_picture *picture, struct css_style *style, struct paint_area *area, struct paint_area *dest)
{

    unsigned int fit = style->objectfit;
    int rw = (picture->ratiowidth) ? (int)picture->ratiowidth : (int)picture->columns;
    int rh = (picture->ratioheight) ? (int)picture->ratioheight : (int)picture->rows;
    unsigned int wide = area->w * rh > area->h * rw;

    dest->w = area->w;
    dest->h = area->h;

    if (!rw || !rh || fit == CSS_FIT_FILL)
    {

        dest->x = area->x;
        dest->y = area->y;

        return;

    }

    if ((fit == CSS_FIT_CONTAIN || fit == CSS_FIT_SCALEDOWN) == wide)
        dest->w = area->h * rw / rh;
    else
        dest->h = area->w * rh / rw;

    if (fit == CSS_FIT_NONE || (fit == CSS_FIT_SCALEDOWN && (int)picture->width && (int)picture->width < dest->w))
    {

        dest->w = (picture->width) ? (int)picture->width : rw;
        dest->h = (picture->height) ? (int)picture->height : rh;

    }

    dest->x = area->x + paintlength(&style->objectposition[0], area->w - dest->w);
    dest->y = area->y + paintlength(&style->objectposition[1], area->h - dest->h);

}

static int sourceposition(int offset, int source, int size)
{

    int numerator = (2 * offset + 1) * source;
    int whole = numerator / (2 * size);
    int fraction = (numerator - whole * 2 * size) * 256 / (2 * size);

    return whole * 256 + fraction - 128;

}

static unsigned int pixelat(unsigned int *pixels, struct layout_picture *picture, int x, int y)
{

    x = (x < 0) ? 0 : (x >= (int)picture->columns) ? (int)picture->columns - 1 : x;
    y = (y < 0) ? 0 : (y >= (int)picture->rows) ? (int)picture->rows - 1 : y;

    return pixels[(unsigned int)y * picture->columns + (unsigned int)x];

}

static unsigned int unpremultiply(unsigned int r, unsigned int g, unsigned int b, unsigned int a, unsigned int weight)
{

    if (!a)
        return 0;

    return ((a / weight) << 24) | ((r / a) << 16) | ((g / a) << 8) | (b / a);

}

static unsigned int samplepicture(unsigned int *pixels, struct layout_picture *picture, int sx, int sy, int stepx, int stepy)
{

    unsigned int r = 0;
    unsigned int g = 0;
    unsigned int b = 0;
    unsigned int a = 0;
    int count;
    int u;
    int v;

    if (stepx <= 256 && stepy <= 256)
    {

        int x0 = (sx >= 0) ? sx / 256 : -1;
        int y0 = (sy >= 0) ? sy / 256 : -1;
        int fx = sx - x0 * 256;
        int fy = sy - y0 * 256;

        for (v = 0; v < 2; v++)
        {

            for (u = 0; u < 2; u++)
            {

                unsigned int color = pixelat(pixels, picture, x0 + u, y0 + v);
                unsigned int weight = (unsigned int)(((u) ? fx : 256 - fx) * ((v) ? fy : 256 - fy)) * (color >> 24);

                r += ((color >> 16) & 0xFF) * weight;
                g += ((color >> 8) & 0xFF) * weight;
                b += (color & 0xFF) * weight;
                a += weight;

            }

        }

        return unpremultiply(r, g, b, a, 65536);

    }

    count = (max(stepx, stepy) + 255) / 256;
    count = (count > 3) ? 3 : count;

    for (v = 0; v < count; v++)
    {

        for (u = 0; u < count; u++)
        {

            int px = sx + 128 - stepx / 2 + stepx * (2 * u + 1) / (2 * count);
            int py = sy + 128 - stepy / 2 + stepy * (2 * v + 1) / (2 * count);
            unsigned int color = pixelat(pixels, picture, (px >= 0) ? px / 256 : -1, (py >= 0) ? py / 256 : -1);
            unsigned int weight = color >> 24;

            r += ((color >> 16) & 0xFF) * weight;
            g += ((color >> 8) & 0xFF) * weight;
            b += (color & 0xFF) * weight;
            a += weight;

        }

    }

    return unpremultiply(r, g, b, a, (unsigned int)(count * count));

}

static void paintpicture(struct paint_canvas *canvas, struct layout_picture *picture, struct paint_area *area, struct paint_area *clip, struct layout_box *box, struct corners *corners, unsigned int opacity)
{

    int x = area->x;
    int y = area->y;
    int w = area->w;
    int h = area->h;

    unsigned int *pixels = canvas->heap + picture->offset / 4;
    unsigned int exact = picture->columns == (unsigned int)w && picture->rows == (unsigned int)h;
    int x0 = max(max(x, clip->x), canvas->clipleft);
    int y0 = max(max(y, clip->y), canvas->cliptop);
    int x1 = min(min(x + w, clip->x + clip->w), canvas->clipright);
    int y1 = min(min(y + h, clip->y + clip->h), canvas->clipbottom);
    int i;
    int j;

    if (w <= 0 || h <= 0)
        return;

    for (j = y0; j < y1; j++)
    {

        unsigned int *row = canvas->pixels + (j - canvas->top) * canvas->width;
        struct insets insets = rowinsets(corners, j - box->y, box->h);
        int left = max(x0, box->x + insets.left);
        int right = min(x1, box->x + box->w - insets.right);
        int sy = sourceposition(j - y, (int)picture->rows, h);
        unsigned int *source = pixels + (unsigned int)(j - y) * picture->columns;

        for (i = left; i < right; i++)
        {

            unsigned int color = fade((exact) ? source[i - x] : samplepicture(pixels, picture, sourceposition(i - x, (int)picture->columns, w), sy, (int)picture->columns * 256 / w, (int)picture->rows * 256 / h), opacity);
            unsigned int alpha = color >> 24;

            if (alpha == 0xFF)
                row[i] = color;
            else if (alpha)
                row[i] = blend(row[i], color);

        }

    }

}

static int paintlength(struct css_length *length, int base)
{

    if (length->unit == CSS_UNIT_PERCENT)
        return (int)((long)base * length->value / 100000) + length->offset;

    return (length->unit == CSS_UNIT_PX) ? length->value : 0;

}

static unsigned int sizetile(struct layout_picture *picture, unsigned int sizemode, struct css_length *sizew, struct css_length *sizeh, int width, int height, struct paint_area *tile)
{

    int iw = (int)picture->width;
    int ih = (int)picture->height;
    int rw = (iw && ih) ? iw : (int)picture->ratiowidth;
    int rh = (iw && ih) ? ih : (int)picture->ratioheight;
    unsigned int ratio = rw > 0 && rh > 0;
    unsigned int mode = sizemode;
    int w = 0;
    int h = 0;

    if (width <= 0 || height <= 0)
        return 0;

    if (mode == CSS_SIZE_LENGTH)
    {

        w = (sizew->unit == CSS_UNIT_AUTO) ? 0 : paintlength(sizew, width);
        h = (sizeh->unit == CSS_UNIT_AUTO) ? 0 : paintlength(sizeh, height);

        if (!w && !h)
            mode = CSS_SIZE_AUTO;

    }

    if (mode == CSS_SIZE_AUTO)
    {

        w = iw;
        h = ih;

        if (!w && !h && ratio)
            mode = CSS_SIZE_CONTAIN;

    }

    if ((mode == CSS_SIZE_COVER || mode == CSS_SIZE_CONTAIN) && ratio)
    {

        unsigned int wide = (long)width * rh > (long)height * rw;

        if (wide == (mode == CSS_SIZE_COVER))
        {

            tile->w = width;
            tile->h = (int)((long)width * rh / rw);

        }

        else
        {

            tile->h = height;
            tile->w = (int)((long)height * rw / rh);

        }

        return tile->w > 0 && tile->h > 0;

    }

    if (mode == CSS_SIZE_COVER || mode == CSS_SIZE_CONTAIN)
    {

        w = width;
        h = height;

    }

    if (w && !h)
        h = (ratio) ? (int)((long)w * rh / rw) : (ih) ? ih : height;
    else if (h && !w)
        w = (ratio) ? (int)((long)h * rw / rh) : (iw) ? iw : width;
    else if (!w && !h)
    {

        w = width;
        h = height;

    }

    tile->w = w;
    tile->h = h;

    return tile->w > 0 && tile->h > 0;

}

static unsigned int gettile(struct layout *layout, unsigned int node, struct paint_area *tile)
{

    struct layout_box *box = &layout->boxes[node];
    struct css_style *style = &layout->styles[node];
    struct layout_picture *picture = &layout->pictures[layout->background[node] - 1];
    int width = box->w - style->borderwidth[CSS_LEFT] - style->borderwidth[CSS_RIGHT];
    int height = box->h - style->borderwidth[CSS_TOP] - style->borderwidth[CSS_BOTTOM];

    return sizetile(picture, style->bgsizemode, &style->bgsize[0], &style->bgsize[1], width, height, tile);

}

static unsigned int getmasktile(struct layout *layout, unsigned int node, struct paint_area *tile)
{

    struct layout_box *box = &layout->boxes[node];
    struct css_layer *mask = &layout->styles[node].mask;
    struct layout_picture *picture = &layout->pictures[layout->mask[node] - 1];

    if (!sizetile(picture, mask->sizemode, &mask->size[0], &mask->size[1], box->w, box->h, tile))
        return 0;

    tile->x = box->x + paintlength(&mask->position[0], box->w - tile->w);
    tile->y = box->y + paintlength(&mask->position[1], box->h - tile->h);

    return 1;

}

static unsigned int maskalpha(unsigned int *pixels, struct layout_picture *picture, struct css_layer *mask, struct paint_area *tile, int x, int y)
{

    int dx = x - tile->x;
    int dy = y - tile->y;

    if (mask->repeat & CSS_REPEAT_X)
        dx = ((dx % tile->w) + tile->w) % tile->w;
    else if (dx < 0 || dx >= tile->w)
        return 0;

    if (mask->repeat & CSS_REPEAT_Y)
        dy = ((dy % tile->h) + tile->h) % tile->h;
    else if (dy < 0 || dy >= tile->h)
        return 0;

    return pixels[(dy * (int)picture->rows / tile->h) * (int)picture->columns + dx * (int)picture->columns / tile->w] >> 24;

}

static void paintbackground(struct paint_canvas *canvas, struct layout *layout, unsigned int node, struct layout_box *box, struct css_style *style, struct corners *corners)
{

    struct layout_picture *picture = &layout->pictures[layout->background[node] - 1];
    int left = box->x + style->borderwidth[CSS_LEFT];
    int top = box->y + style->borderwidth[CSS_TOP];
    int width = box->w - style->borderwidth[CSS_LEFT] - style->borderwidth[CSS_RIGHT];
    int height = box->h - style->borderwidth[CSS_TOP] - style->borderwidth[CSS_BOTTOM];
    int saved[4];
    struct paint_area tile;
    int x;
    int y;

    if (!picture->columns || !gettile(layout, node, &tile))
        return;

    tile.x = left + paintlength(&style->bgposition[0], width - tile.w);
    tile.y = top + paintlength(&style->bgposition[1], height - tile.h);

    saved[0] = canvas->clipleft;
    saved[1] = canvas->cliptop;
    saved[2] = canvas->clipright;
    saved[3] = canvas->clipbottom;
    canvas->clipleft = max(canvas->clipleft, left);
    canvas->cliptop = max(canvas->cliptop, top);
    canvas->clipright = min(canvas->clipright, left + width);
    canvas->clipbottom = min(canvas->clipbottom, top + height);

    if (style->bgrepeat & CSS_REPEAT_X)
        tile.x -= ((tile.x - left) / tile.w + 1) * tile.w;

    if (style->bgrepeat & CSS_REPEAT_Y)
        tile.y -= ((tile.y - top) / tile.h + 1) * tile.h;

    for (y = tile.y; y < top + height && y < canvas->clipbottom; y += tile.h)
    {

        for (x = tile.x; x < left + width && x < canvas->clipright; x += tile.w)
        {

            struct paint_area area;

            area.x = x;
            area.y = y;
            area.w = tile.w;
            area.h = tile.h;

            if (x + tile.w > canvas->clipleft && y + tile.h > canvas->cliptop)
                paintpicture(canvas, picture, &area, &area, box, corners, style->opacity);

            if (!(style->bgrepeat & CSS_REPEAT_X))
                break;

        }

        if (!(style->bgrepeat & CSS_REPEAT_Y))
            break;

    }

    canvas->clipleft = saved[0];
    canvas->cliptop = saved[1];
    canvas->clipright = saved[2];
    canvas->clipbottom = saved[3];

}

static int padding(struct css_length *length)
{

    return (length->unit == CSS_UNIT_PX) ? length->value : 0;

}

static void paintlayers(struct paint_canvas *canvas, struct layout *layout, unsigned int node, struct layout_box *box, struct css_style *style, struct corners *corners)
{

    unsigned int i;

    if (layout->background[node] && style->gradienttop)
        paintbackground(canvas, layout, node, box, style, corners);

    if (style->gradient && !style->textclip)
    {

        for (i = (style->gradientlayers) ? style->gradientlayers : 1; i > 0; i--)
            paintgradient(canvas, &layout->gradients[style->gradient + i - 2], box, corners, style->opacity);

    }

    if (layout->background[node] && !style->gradienttop)
        paintbackground(canvas, layout, node, box, style, corners);

}

static void paintbox(struct paint_canvas *canvas, struct layout *layout, unsigned int node, struct layout_box *box, struct css_style *style, unsigned int backdrop)
{

    struct corners corners = getcorners(style, box);
    int bt = style->borderwidth[CSS_TOP];
    int bb = style->borderwidth[CSS_BOTTOM];
    int bl = style->borderwidth[CSS_LEFT];
    int br = style->borderwidth[CSS_RIGHT];
    unsigned int background = style->background;
    int j;

    if (style->textclip || !backdrop)
        background = 0;

    if (!isrounded(&corners))
    {

        int cl = (style->backgroundclip == CSS_CLIP_BORDER) ? 0 : bl + ((style->backgroundclip == CSS_CLIP_CONTENT) ? padding(&style->padding[CSS_LEFT]) : 0);
        int cr = (style->backgroundclip == CSS_CLIP_BORDER) ? 0 : br + ((style->backgroundclip == CSS_CLIP_CONTENT) ? padding(&style->padding[CSS_RIGHT]) : 0);
        int ct = (style->backgroundclip == CSS_CLIP_BORDER) ? 0 : bt + ((style->backgroundclip == CSS_CLIP_CONTENT) ? padding(&style->padding[CSS_TOP]) : 0);
        int cb = (style->backgroundclip == CSS_CLIP_BORDER) ? 0 : bb + ((style->backgroundclip == CSS_CLIP_CONTENT) ? padding(&style->padding[CSS_BOTTOM]) : 0);

        fill(canvas, box->x + cl, box->y + ct, box->w - cl - cr, box->h - ct - cb, fade(background, style->opacity));

        if (backdrop)
            paintlayers(canvas, layout, node, box, style, &corners);

        if (style->insetshadow)
            paintinset(canvas, box, style);

        if (ismitred(style))
        {

            paintmitred(canvas, box, style);

            return;

        }

        fill(canvas, box->x, box->y, box->w, bt, fade(style->bordercolor[CSS_TOP], style->opacity));
        fill(canvas, box->x, box->y + box->h - bb, box->w, bb, fade(style->bordercolor[CSS_BOTTOM], style->opacity));
        fill(canvas, box->x, box->y, bl, box->h, fade(style->bordercolor[CSS_LEFT], style->opacity));
        fill(canvas, box->x + box->w - br, box->y, br, box->h, fade(style->bordercolor[CSS_RIGHT], style->opacity));

        return;

    }

    for (j = 0; j < box->h; j++)
    {

        struct insets insets = rowinsets(&corners, j, box->h);

        fill(canvas, box->x + insets.left, box->y + j, box->w - insets.left - insets.right, 1, fade(background, style->opacity));

    }

    if (backdrop)
        paintlayers(canvas, layout, node, box, style, &corners);

    if (bt || bb || bl || br)
    {

        struct corners inner;
        int innerheight = box->h - bt - bb;
        int innerwidth = box->w - bl - br;

        inner.rx[CSS_TOPLEFT] = max(corners.rx[CSS_TOPLEFT] - bl, 0);
        inner.ry[CSS_TOPLEFT] = max(corners.ry[CSS_TOPLEFT] - bt, 0);
        inner.rx[CSS_TOPRIGHT] = max(corners.rx[CSS_TOPRIGHT] - br, 0);
        inner.ry[CSS_TOPRIGHT] = max(corners.ry[CSS_TOPRIGHT] - bt, 0);
        inner.rx[CSS_BOTTOMRIGHT] = max(corners.rx[CSS_BOTTOMRIGHT] - br, 0);
        inner.ry[CSS_BOTTOMRIGHT] = max(corners.ry[CSS_BOTTOMRIGHT] - bb, 0);
        inner.rx[CSS_BOTTOMLEFT] = max(corners.rx[CSS_BOTTOMLEFT] - bl, 0);
        inner.ry[CSS_BOTTOMLEFT] = max(corners.ry[CSS_BOTTOMLEFT] - bb, 0);

        for (j = 0; j < box->h; j++)
        {

            struct insets outer = rowinsets(&corners, j, box->h);
            int y = box->y + j;

            if (j < bt || j >= box->h - bb || innerwidth <= 0)
            {

                fill(canvas, box->x + outer.left, y, box->w - outer.left - outer.right, 1, fade(style->bordercolor[(j < bt) ? CSS_TOP : CSS_BOTTOM], style->opacity));

            }

            else
            {

                struct insets insets = rowinsets(&inner, j - bt, innerheight);

                fill(canvas, box->x + outer.left, y, bl + insets.left - outer.left, 1, fade(style->bordercolor[CSS_LEFT], style->opacity));
                fill(canvas, box->x + box->w - br - insets.right, y, br + insets.right - outer.right, 1, fade(style->bordercolor[CSS_RIGHT], style->opacity));

            }

        }

    }

}

static void paintmasked(struct paint_canvas *canvas, struct layout *layout, unsigned int node, struct layout_box *box, struct css_style *style, unsigned int backdrop)
{

    struct layout_picture *picture = &layout->pictures[layout->mask[node] - 1];
    unsigned int *pixels = canvas->heap + picture->offset / 4;
    int x0 = max(box->x, canvas->clipleft);
    int y0 = max(box->y, canvas->cliptop);
    int x1 = min(box->x + box->w, canvas->clipright);
    int y1 = min(box->y + box->h, canvas->clipbottom);
    int w = x1 - x0;
    struct paint_area tile;
    int i;
    int j;

    if (w <= 0 || y1 <= y0 || !picture->columns || !getmasktile(layout, node, &tile))
        return;

    if (!canvas->scratch || (unsigned int)(w * (y1 - y0)) > canvas->scratchsize)
    {

        paintbox(canvas, layout, node, box, style, backdrop);

        return;

    }

    for (j = y0; j < y1; j++)
        buffer_copy(canvas->scratch + (j - y0) * w, canvas->pixels + (j - canvas->top) * canvas->width + x0, w * 4);

    paintbox(canvas, layout, node, box, style, backdrop);

    for (j = y0; j < y1; j++)
    {

        unsigned int *row = canvas->pixels + (j - canvas->top) * canvas->width;
        unsigned int *saved = canvas->scratch + (j - y0) * w;

        for (i = x0; i < x1; i++)
        {

            unsigned int alpha = maskalpha(pixels, picture, &style->mask, &tile, i, j);

            if (alpha != 0xFF)
                row[i] = mixchannel(saved[i - x0], row[i], 16, alpha, 255) | mixchannel(saved[i - x0], row[i], 8, alpha, 255) | mixchannel(saved[i - x0], row[i], 0, alpha, 255) | 0xFF000000;

        }

    }

}

static void paintfieldset(struct paint_canvas *canvas, struct layout *layout, unsigned int node, struct layout_box *box, struct css_style *style, struct layout_box *legend)
{

    struct css_style plain;
    struct layout_box below;
    int bt = style->borderwidth[CSS_TOP];
    int offset = max(legend->y + legend->h / 2 - bt / 2 - box->y, 0);
    unsigned int color = fade(style->bordercolor[CSS_TOP], style->opacity);

    buffer_copy(&plain, style, sizeof (struct css_style));

    plain.borderwidth[CSS_TOP] = 0;
    below.x = box->x;
    below.y = box->y + offset;
    below.w = box->w;
    below.h = box->h - offset;
    below.definite = box->definite;
    below.placed = box->placed;

    paintbox(canvas, layout, node, &below, &plain, 1);
    fill(canvas, below.x, below.y, legend->x - below.x, bt, color);
    fill(canvas, legend->x + legend->w, below.y, below.x + below.w - legend->x - legend->w, bt, color);

}

static void paintplaceholder(struct paint_canvas *canvas, struct layout_box *box)
{

    if (box->w <= 0 || box->h <= 0)
        return;

    fill(canvas, box->x, box->y, box->w, 1, PLACEHOLDER);
    fill(canvas, box->x, box->y + box->h - 1, box->w, 1, PLACEHOLDER);
    fill(canvas, box->x, box->y, 1, box->h, PLACEHOLDER);
    fill(canvas, box->x + box->w - 1, box->y, 1, box->h, PLACEHOLDER);

}

static void paintglyph(struct paint_canvas *canvas, struct font_set *fonts, struct font_glyph *glyph, int x, int y, unsigned int color, struct shade *shade)
{

    unsigned char *coverage = font_getcoverage(fonts, glyph);
    int left = x + glyph->left;
    int top = y + glyph->top;
    int x0 = (left < canvas->clipleft) ? canvas->clipleft : left;
    int y0 = (top < canvas->cliptop) ? canvas->cliptop : top;
    int x1 = (left + (int)glyph->width > canvas->clipright) ? canvas->clipright : left + (int)glyph->width;
    int y1 = (top + (int)glyph->height > canvas->clipbottom) ? canvas->clipbottom : top + (int)glyph->height;
    int i;
    int j;

    for (j = y0; j < y1; j++)
    {

        unsigned int *row = canvas->pixels + (j - canvas->top) * canvas->width;
        unsigned char *source = coverage + (j - top) * glyph->width - left;

        for (i = x0; i < x1; i++)
        {

            unsigned int ink = (shade) ? shadeat(shade, i, j) : color;
            unsigned int alpha = (ink >> 24) * source[i] / 255;

            if (alpha)
                row[i] = blend(row[i], (alpha << 24) | (ink & 0xFFFFFF));

        }

    }

}

static void painttext(struct paint_canvas *canvas, struct layout *layout, struct layout_fragment *fragment, struct css_style *style, unsigned int color, struct shade *shade)
{

    struct font_choice choice;
    char *text = (fragment->type == LAYOUT_FRAGMENT_TEXT) ? layout->document->text + fragment->text : layout->text + fragment->text;
    int baseline = fragment->y + fragment->ascent;
    int pen = fragment->x * 64;
    unsigned int previous = 0;
    unsigned int last = (fragment->type == LAYOUT_FRAGMENT_TEXT && fragment->text) ? (unsigned char)layout->document->text[fragment->text - 1] : 0;
    unsigned int space = 0;
    unsigned int i = 0;

    if (fragment->y + fragment->h <= canvas->top || fragment->y >= canvas->top + (int)canvas->height)
        return;

    choice.face = fragment->face;
    choice.size = fragment->size;

    while (i < fragment->length)
    {

        unsigned int codepoint;
        struct font_glyph *glyph;

        if (fragment->collapse && (text[i] == ' ' || text[i] == '\n' || text[i] == '\t' || text[i] == '\r' || text[i] == '\f'))
        {

            if (!space)
                pen += font_getglyph(layout->fonts, &choice, ' ')->advance + (style->letterspacing + style->wordspacing + fragment->justify) * 64;

            previous = 0;
            last = ' ';
            space = 1;
            i++;

            continue;

        }

        space = 0;
        i += utf8_read(text + i, fragment->length - i, &codepoint);
        glyph = font_render(layout->fonts, &choice, font_setcase(codepoint, fragment->casing, last));
        last = codepoint;
        pen += font_getkerning(layout->fonts, &choice, previous, glyph->id);

        paintglyph(canvas, layout->fonts, glyph, (pen + 32) / 64, baseline, color, shade);

        pen += glyph->advance + style->letterspacing * 64;
        previous = (codepoint == ' ') ? 0 : glyph->id;

    }

}

static void painttextshadow(struct paint_canvas *canvas, struct layout *layout, struct layout_fragment *fragment, struct css_style *style)
{

    int x = fragment->x;
    int y = fragment->y;
    int spread = style->textshadowblur / 2;
    unsigned int alpha = (style->textshadow >> 24) * style->opacity / 255;
    unsigned int i;

    if (!spread)
    {

        fragment->x = x + style->textshadowx;
        fragment->y = y + style->textshadowy;

        painttext(canvas, layout, fragment, style, (alpha << 24) | (style->textshadow & 0xFFFFFF), 0);

    }

    else
    {

        for (i = 0; i < SHADOWTAPS; i++)
        {

            fragment->x = x + style->textshadowx + ((i == 1) ? -spread : (i == 2) ? spread : 0);
            fragment->y = y + style->textshadowy + ((i == 3) ? -spread : (i == 4) ? spread : 0);

            painttext(canvas, layout, fragment, style, ((alpha / SHADOWTAPS) << 24) | (style->textshadow & 0xFFFFFF), 0);

        }

    }

    fragment->x = x;
    fragment->y = y;

}

static void paintround(struct paint_canvas *canvas, int x, int y, int size, int thickness, unsigned int color)
{

    int outer = size * size * 4;
    int inner = (size - thickness * 2 > 0) ? (size - thickness * 2) * (size - thickness * 2) * 4 : -1;
    int i;
    int j;

    for (j = 0; j < size; j++)
    {

        for (i = 0; i < size; i++)
        {

            unsigned int coverage = 0;
            int sx;
            int sy;

            for (sy = 0; sy < 4; sy++)
            {

                for (sx = 0; sx < 4; sx++)
                {

                    int dx = (i * 4 + sx) * 4 + 2 - size * 8;
                    int dy = (j * 4 + sy) * 4 + 2 - size * 8;
                    int distance = dx * dx + dy * dy;

                    if (distance <= outer * 16 && distance > inner * 16)
                        coverage++;

                }

            }

            if (coverage)
                fill(canvas, x + i, y + j, 1, 1, fade(color, coverage * 0xFF / 16));

        }

    }

}

static void paintdecoration(struct paint_canvas *canvas, int x, int y, int w, int thickness, unsigned int color, unsigned int decorationstyle)
{

    int i;

    switch (decorationstyle)
    {

    case CSS_DECORATIONSTYLE_DOTTED:
        for (i = 0; i < w; i += thickness * 2)
            fill(canvas, x + i, y, min(thickness, w - i), thickness, color);

        break;

    case CSS_DECORATIONSTYLE_DASHED:
        for (i = 0; i < w; i += thickness * 6)
            fill(canvas, x + i, y, min(thickness * 3, w - i), thickness, color);

        break;

    case CSS_DECORATIONSTYLE_DOUBLE:
        fill(canvas, x, y, w, thickness, color);
        fill(canvas, x, y + thickness * 2, w, thickness, color);

        break;

    case CSS_DECORATIONSTYLE_WAVY:
        for (i = 0; i < w; i++)
        {

            int phase = i % (thickness * 4);

            fill(canvas, x + i, y + ((phase < thickness * 2) ? phase : thickness * 4 - phase) - thickness, 1, thickness, color);

        }

        break;

    default:
        fill(canvas, x, y, w, thickness, color);

        break;

    }

}

static void paintmarker(struct paint_canvas *canvas, struct layout_fragment *fragment, unsigned int color)
{

    int size = (fragment->w > 2) ? fragment->w - 2 : 1;
    int top = fragment->y + fragment->ascent - fragment->h / 4 - size / 2;
    int thickness = (size > 6) ? 2 : 1;

    if (fragment->text == CSS_LIST_DISCLOSURECLOSED)
    {

        int width = size * 7 / 8;
        int i;

        for (i = 0; i < size; i++)
        {

            int distance = (2 * i > size - 1) ? 2 * i - (size - 1) : (size - 1) - 2 * i;

            fill(canvas, fragment->x, top + i, width * (size - distance) / size, 1, color);

        }

    }

    else if (fragment->text == CSS_LIST_DISCLOSUREOPEN)
    {

        int height = size * 7 / 8;
        int i;

        for (i = 0; i < height; i++)
        {

            int span = size * (height - i) / height;

            fill(canvas, fragment->x + (size - span) / 2, top + (size - height) / 2 + i, span, 1, color);

        }

    }

    else if (fragment->text == CSS_LIST_SQUARE)
        fill(canvas, fragment->x, top, size, size, color);
    else
        paintround(canvas, fragment->x, top, size, (fragment->text == CSS_LIST_CIRCLE) ? thickness : size, color);

}

static unsigned int isinside(struct html_document *document, unsigned int node, unsigned int ancestor)
{

    while (node && node != ancestor)
        node = document->nodes[node].parent;

    return node == ancestor;

}

static void paintinline(struct paint_canvas *canvas, struct layout *layout, unsigned int index, unsigned int node)
{

    struct layout_fragment *fragment = &layout->fragments[index];
    struct css_style *style = &layout->styles[node];
    struct html_document *document = layout->document;
    unsigned int first = !index || !isinside(document, layout->fragments[index - 1].node, node);
    unsigned int last = index + 1 >= layout->fragmentcount || !isinside(document, layout->fragments[index + 1].node, node);
    int bt = style->borderwidth[CSS_TOP];
    int bb = style->borderwidth[CSS_BOTTOM];
    int bl = (first) ? style->borderwidth[CSS_LEFT] : 0;
    int br = (last) ? style->borderwidth[CSS_RIGHT] : 0;
    int x = fragment->x - ((first) ? bl + padding(&style->padding[CSS_LEFT]) : 0);
    int y = fragment->y - bt - padding(&style->padding[CSS_TOP]);
    int w = fragment->x + fragment->w + ((last) ? br + padding(&style->padding[CSS_RIGHT]) : 0) - x;
    int h = fragment->y + fragment->h + bb + padding(&style->padding[CSS_BOTTOM]) - y;

    fill(canvas, x, y, w, h, (style->textclip) ? 0 : fade(style->background, style->opacity));
    fill(canvas, x, y, w, bt, fade(style->bordercolor[CSS_TOP], style->opacity));
    fill(canvas, x, y + h - bb, w, bb, fade(style->bordercolor[CSS_BOTTOM], style->opacity));
    fill(canvas, x, y, bl, h, fade(style->bordercolor[CSS_LEFT], style->opacity));
    fill(canvas, x + w - br, y, br, h, fade(style->bordercolor[CSS_RIGHT], style->opacity));

}

static void paintinlines(struct paint_canvas *canvas, struct layout *layout, unsigned int index)
{

    struct html_document *document = layout->document;
    struct layout_fragment *fragment = &layout->fragments[index];
    unsigned int inlines[INLINES];
    unsigned int count = 0;
    unsigned int node;

    if (fragment->type != LAYOUT_FRAGMENT_TEXT)
        return;

    for (node = document->nodes[fragment->node].parent; node && count < INLINES && document->nodes[node].type == HTML_NODE_ELEMENT && layout->styles[node].display == CSS_DISPLAY_INLINE; node = document->nodes[node].parent)
        inlines[count++] = node;

    while (count--)
    {

        if (!layout->styles[inlines[count]].hidden)
            paintinline(canvas, layout, index, inlines[count]);

    }

}

static void paintfragment(struct paint_canvas *canvas, struct layout *layout, struct layout_fragment *fragment)
{

    struct html_document *document = layout->document;
    unsigned int owner = (fragment->type == LAYOUT_FRAGMENT_TEXT) ? document->nodes[fragment->node].parent : fragment->node;
    struct css_style *style = &layout->styles[owner];
    unsigned int color = fade(style->color, style->opacity);
    int thickness = (fragment->size + 8) / 16;
    unsigned int clip = owner;
    unsigned int clipped = 0;
    struct shade shade;

    if (style->hidden)
        return;

    while (clip && document->nodes[clip].type == HTML_NODE_ELEMENT && !layout->styles[clip].textclip && layout->styles[clip].display == CSS_DISPLAY_INLINE)
        clip = document->nodes[clip].parent;

    if (clip && layout->styles[clip].textclip)
    {

        struct css_style *clipstyle = &layout->styles[clip];

        if (clipstyle->gradient && layout->boxes[clip].placed && fragment->type == LAYOUT_FRAGMENT_TEXT)
        {

            initshade(&shade, &layout->gradients[clipstyle->gradient - 1], &layout->boxes[clip], style->opacity);
            painttext(canvas, layout, fragment, style, color, &shade);

            return;

        }

        color = fade(clipstyle->background, style->opacity);
        clipped = 1;

    }

    if (fragment->type == LAYOUT_FRAGMENT_PLACEHOLDER)
        color = fade(style->placeholder, style->opacity);

    if (fragment->type == LAYOUT_FRAGMENT_MARKER)
    {

        paintmarker(canvas, fragment, color);

        return;

    }

    if (style->textshadow >> 24)
        painttextshadow(canvas, layout, fragment, style);

    painttext(canvas, layout, fragment, style, color, 0);

    if (style->decoration && !clipped)
        color = fade(style->decorationcolor, style->opacity);

    if (style->decoration & CSS_DECORATION_UNDERLINE)
        paintdecoration(canvas, fragment->x, fragment->y + fragment->ascent + ((style->underlineoffsetset) ? style->underlineoffset : thickness), fragment->w, thickness, color, style->decorationstyle);

    if (style->decoration & CSS_DECORATION_LINETHROUGH)
        paintdecoration(canvas, fragment->x, fragment->y + fragment->ascent - fragment->size * 3 / 10, fragment->w, thickness, color, style->decorationstyle);

}

static void setclip(struct paint_canvas *canvas, struct layout *layout, unsigned int node)
{

    struct html_document *document = layout->document;
    unsigned int self = node;

    canvas->clipleft = 0;
    canvas->cliptop = canvas->top;
    canvas->clipright = canvas->width;
    canvas->clipbottom = canvas->top + canvas->height;

    while (node)
    {

        struct layout_box *box = &layout->boxes[node];
        struct css_style *style = &layout->styles[node];
        unsigned int parent = document->nodes[node].parent;
        int left;
        int top;
        int right;
        int bottom;

        if (document->nodes[node].type != HTML_NODE_ELEMENT)
        {

            node = parent;

            continue;

        }

        if (style->position == CSS_POSITION_FIXED)
            parent = 0;

        if (style->position == CSS_POSITION_ABSOLUTE)
        {

            while (parent && layout->styles[parent].position == CSS_POSITION_STATIC)
                parent = document->nodes[parent].parent;

        }

        if (style->clippath && box->placed)
        {

            left = box->x + paintlength(&style->clippathinset[CSS_LEFT], box->w);
            top = box->y + paintlength(&style->clippathinset[CSS_TOP], box->h);
            right = box->x + box->w - paintlength(&style->clippathinset[CSS_RIGHT], box->w);
            bottom = box->y + box->h - paintlength(&style->clippathinset[CSS_BOTTOM], box->h);

            if (canvas->clipleft < left)
                canvas->clipleft = left;

            if (canvas->cliptop < top)
                canvas->cliptop = top;

            if (canvas->clipright > right)
                canvas->clipright = right;

            if (canvas->clipbottom > bottom)
                canvas->clipbottom = bottom;

        }

        if (style->clipping && box->placed && (style->position == CSS_POSITION_ABSOLUTE || style->position == CSS_POSITION_FIXED))
        {

            left = box->x + ((style->clipauto & (1 << CSS_LEFT)) ? 0 : style->clip[CSS_LEFT]);
            top = box->y + ((style->clipauto & (1 << CSS_TOP)) ? 0 : style->clip[CSS_TOP]);
            right = box->x + ((style->clipauto & (1 << CSS_RIGHT)) ? box->w : style->clip[CSS_RIGHT]);
            bottom = box->y + ((style->clipauto & (1 << CSS_BOTTOM)) ? box->h : style->clip[CSS_BOTTOM]);

            if (canvas->clipleft < left)
                canvas->clipleft = left;

            if (canvas->cliptop < top)
                canvas->cliptop = top;

            if (canvas->clipright > right)
                canvas->clipright = right;

            if (canvas->clipbottom > bottom)
                canvas->clipbottom = bottom;

        }

        if (node == self || !style->overflow || !box->placed || node == document->html || node == document->body)
        {

            node = parent;

            continue;

        }

        left = box->x + style->borderwidth[CSS_LEFT];
        top = box->y + style->borderwidth[CSS_TOP];
        right = box->x + box->w - style->borderwidth[CSS_RIGHT];
        bottom = box->y + box->h - style->borderwidth[CSS_BOTTOM];

        if (canvas->clipleft < left)
            canvas->clipleft = left;

        if (canvas->cliptop < top)
            canvas->cliptop = top;

        if (canvas->clipright > right)
            canvas->clipright = right;

        if (canvas->clipbottom > bottom)
            canvas->clipbottom = bottom;

        node = parent;

    }

}

struct paint_area paint_getcontent(struct layout *layout, unsigned int node)
{

    struct layout_box *box = &layout->boxes[node];
    struct css_style *style = &layout->styles[node];
    struct paint_area area;

    area.x = box->x + style->borderwidth[CSS_LEFT] + padding(&style->padding[CSS_LEFT]);
    area.y = box->y + style->borderwidth[CSS_TOP] + padding(&style->padding[CSS_TOP]);
    area.w = box->w - style->borderwidth[CSS_LEFT] - style->borderwidth[CSS_RIGHT] - padding(&style->padding[CSS_LEFT]) - padding(&style->padding[CSS_RIGHT]);
    area.h = box->h - style->borderwidth[CSS_TOP] - style->borderwidth[CSS_BOTTOM] - padding(&style->padding[CSS_TOP]) - padding(&style->padding[CSS_BOTTOM]);

    return area;

}

static unsigned int hasbackground(struct css_style *style)
{

    return (style->background >> 24) || (style->gradient && !style->textclip);

}

static unsigned int canvasnode(struct layout *layout)
{

    struct html_document *document = layout->document;
    struct css_style *body = (document->body) ? &layout->styles[document->body] : 0;

    if (!document->html || layout->styles[document->html].display == CSS_DISPLAY_NONE)
        return 0;

    if (hasbackground(&layout->styles[document->html]))
        return document->html;

    if (body && body->display != CSS_DISPLAY_NONE && !body->contents && hasbackground(body))
        return document->body;

    return 0;

}

unsigned int paint_getfitted(struct layout *layout, unsigned int node, struct paint_area *dest)
{

    struct paint_area area = paint_getcontent(layout, node);

    if (!layout->picture[node] || !layout->boxes[node].placed)
        return 0;

    fitpicture(&layout->pictures[layout->picture[node] - 1], &layout->styles[node], &area, dest);

    return dest->w > 0 && dest->h > 0;

}

unsigned int paint_gettile(struct layout *layout, unsigned int node, struct paint_area *tile)
{

    if (!layout->background[node] || !layout->boxes[node].placed)
        return 0;

    return gettile(layout, node, tile);

}

unsigned int paint_getmasktile(struct layout *layout, unsigned int node, struct paint_area *tile)
{

    if (!layout->mask[node] || !layout->boxes[node].placed)
        return 0;

    return getmasktile(layout, node, tile);

}

unsigned int paint_getbackground(struct layout *layout)
{

    unsigned int node = canvasnode(layout);
    unsigned int color = (node) ? layout->styles[node].background : 0;

    return (color >> 24) ? blend(WHITE, color) : WHITE;

}

static void paintstroke(struct paint_canvas *canvas, int x0, int y0, int x1, int y1, int thickness, unsigned int color)
{

    int dx = x1 - x0;
    int dy = y1 - y0;
    int steps = max((dx < 0) ? -dx : dx, (dy < 0) ? -dy : dy) * 2;
    int i;

    for (i = 0; i <= steps; i++)
        fill(canvas, x0 + ((steps) ? dx * i / steps : 0), y0 + ((steps) ? dy * i / steps : 0), thickness, thickness, color);

}

static unsigned int isgauge(struct html_document *document, unsigned int node)
{

    char *name;

    if (document->nodes[node].tag != HTML_TAG_OTHER)
        return 0;

    name = html_getstring(document, document->nodes[node].name);

    return cstring_match(name, "progress") || cstring_match(name, "meter");

}

static int readmilli(char *text, int fallback)
{

    int value = 0;
    int fraction = 0;
    int scale = 100;
    unsigned int negative = 0;
    unsigned int digits = 0;

    if (!text)
        return fallback;

    if (text[0] == '-')
    {

        negative = 1;
        text++;

    }

    for (; cstring_isdigit(text[0]) && value < 1000000; text++, digits++)
        value = value * 10 + text[0] - '0';

    if (text[0] == '.')
    {

        for (text++; cstring_isdigit(text[0]); text++, digits++)
        {

            fraction += (text[0] - '0') * scale;
            scale /= 10;

        }

    }

    if (!digits)
        return fallback;

    return (negative) ? -(value * 1000 + fraction) : value * 1000 + fraction;

}

static void paintpill(struct paint_canvas *canvas, int x, int y, int w, int h, unsigned int color)
{

    if (w < h)
        w = h;

    paintround(canvas, x, y, h, h, color);
    paintround(canvas, x + w - h, y, h, h, color);
    fill(canvas, x + h / 2, y, w - h, h, color);

}

static int gaugefraction(struct html_document *document, unsigned int node, int width, unsigned int meter)
{

    int low = (meter) ? readmilli(html_getattribute(document, node, "min"), 0) : 0;
    int high = readmilli(html_getattribute(document, node, "max"), (meter) ? 1000 : 100000);
    int value = readmilli(html_getattribute(document, node, "value"), (meter) ? 0 : -1);

    if (value < 0 && !meter)
        return -1;

    if (high <= low)
        return 0;

    value = (value < low) ? low : (value > high) ? high : value;

    return (int)((long)(value - low) * width / (high - low));

}

static void paintgauge(struct paint_canvas *canvas, struct layout *layout, unsigned int node, struct layout_box *box, struct css_style *style, unsigned int meter)
{

    int filled = gaugefraction(layout->document, node, box->w - 2, meter);
    int height = max(box->h / 2, 4);
    int top = box->y + (box->h - height) / 2;

    paintpill(canvas, box->x, top, box->w, height, fade(CONTROLBORDER, style->opacity));
    paintpill(canvas, box->x + 1, top + 1, box->w - 2, height - 2, fade(CONTROLTRACK, style->opacity));

    if (filled > 0)
        paintpill(canvas, box->x + 1, top + 1, filled, height - 2, fade((meter) ? CONTROLMETER : CONTROLACCENT, style->opacity));

}

static void paintrange(struct paint_canvas *canvas, struct html_document *document, unsigned int node, struct layout_box *box, struct css_style *style)
{

    int low = readmilli(html_getattribute(document, node, "min"), 0);
    int high = readmilli(html_getattribute(document, node, "max"), 100000);
    int value = readmilli(html_getattribute(document, node, "value"), (low + high) / 2);
    int thumb = min(box->h, 16);
    int travel = box->w - thumb;
    int track = box->y + box->h / 2 - 3;
    int position;

    if (high <= low || travel <= 0)
        return;

    value = (value < low) ? low : (value > high) ? high : value;
    position = box->x + (int)((long)(value - low) * travel / (high - low));

    paintpill(canvas, box->x, track, box->w, 6, fade(CONTROLBORDER, style->opacity));
    paintpill(canvas, box->x + 1, track + 1, box->w - 2, 4, fade(CONTROLTRACK, style->opacity));
    paintpill(canvas, box->x, track, position - box->x + thumb / 2, 6, fade(CONTROLACCENT, style->opacity));
    paintround(canvas, position, box->y + (box->h - thumb) / 2, thumb, thumb, fade(CONTROLACCENT, style->opacity));

}

static void paintswatch(struct paint_canvas *canvas, struct html_document *document, unsigned int node, struct layout_box *box, struct css_style *style)
{

    char *value = html_getattribute(document, node, "value");
    struct css_color color = css_parsecolor((value) ? value : "#000000", (value) ? cstring_length(value) : 7);
    int inset = style->borderwidth[CSS_LEFT] + 4;

    if (box->w > inset * 2 && box->h > inset * 2)
    {

        fill(canvas, box->x + inset, box->y + inset, box->w - inset * 2, box->h - inset * 2, fade(CONTROLBORDER, style->opacity));
        fill(canvas, box->x + inset + 1, box->y + inset + 1, box->w - inset * 2 - 2, box->h - inset * 2 - 2, fade((color.valid) ? color.value | 0xFF000000 : 0xFF000000, style->opacity));

    }

}

static void painttable(struct paint_canvas *canvas, struct layout *layout, unsigned int node, struct layout_box *box, struct css_style *style)
{

    struct layout_box framed;
    int top = layout_tabletop(layout, node);

    framed.x = box->x;
    framed.y = top;
    framed.w = box->w;
    framed.h = box->y + box->h - top;
    framed.definite = box->definite;
    framed.placed = box->placed;

    if (framed.h > 0)
        paintbox(canvas, layout, node, &framed, style, 1);

}

static void paintcontrol(struct paint_canvas *canvas, struct layout *layout, unsigned int node, struct layout_box *box, struct css_style *style)
{

    struct html_document *document = layout->document;
    char *type = html_getattribute(document, node, "type");
    unsigned int checked = html_getattribute(document, node, "checked") != 0;
    int size = min(box->w, box->h);
    int x = box->x + (box->w - size) / 2;
    int y = box->y + (box->h - size) / 2;

    if (document->nodes[node].tag == HTML_TAG_SELECT)
    {

        int cx = box->x + box->w - style->borderwidth[CSS_RIGHT] - 9;
        int cy = box->y + box->h / 2;

        if (!html_isdropdown(document, node))
            return;

        paintstroke(canvas, cx - 4, cy - 2, cx, cy + 2, 2, fade(style->color, style->opacity));
        paintstroke(canvas, cx, cy + 2, cx + 4, cy - 2, 2, fade(style->color, style->opacity));

        return;

    }

    if (document->nodes[node].tag != HTML_TAG_INPUT)
    {

        if (style->widgetfallback)
            return;

        paintgauge(canvas, layout, node, box, style, cstring_match(html_getstring(document, document->nodes[node].name), "meter"));

        return;

    }

    if (type && cstring_match(type, "range"))
    {

        paintrange(canvas, document, node, box, style);

        return;

    }

    if (type && cstring_match(type, "color") && !style->widgetfallback)
    {

        paintswatch(canvas, document, node, box, style);

        return;

    }

    if (size <= 4 || !type)
        return;

    if (cstring_match(type, "checkbox"))
    {

        fill(canvas, x + 1, y, size - 2, size, (checked) ? CONTROLACCENT : WHITE);
        fill(canvas, x, y + 1, size, size - 2, (checked) ? CONTROLACCENT : WHITE);

        if (checked)
        {

            paintstroke(canvas, x + size * 3 / 13, y + size * 6 / 13, x + size * 5 / 13, y + size * 8 / 13, max(size / 7, 1), WHITE);
            paintstroke(canvas, x + size * 5 / 13, y + size * 8 / 13, x + size * 9 / 13, y + size * 3 / 13, max(size / 7, 1), WHITE);

            return;

        }

        fill(canvas, x + 1, y, size - 2, 1, CONTROLBORDER);
        fill(canvas, x + 1, y + size - 1, size - 2, 1, CONTROLBORDER);
        fill(canvas, x, y + 1, 1, size - 2, CONTROLBORDER);
        fill(canvas, x + size - 1, y + 1, 1, size - 2, CONTROLBORDER);

    }

    else if (cstring_match(type, "radio"))
    {

        paintround(canvas, x, y, size, size, (checked) ? CONTROLACCENT : CONTROLBORDER);
        paintround(canvas, x + 1, y + 1, size - 2, size, WHITE);

        if (checked)
        {

            paintround(canvas, x + 1, y + 1, size - 2, size, CONTROLACCENT);
            paintround(canvas, x + 2, y + 2, size - 4, size, WHITE);
            paintround(canvas, x + 3, y + 3, size - 6, size, CONTROLACCENT);

        }

    }

}

static void paintboxes(struct paint_canvas *canvas, struct layout *layout, unsigned int layer)
{

    struct html_document *document = layout->document;
    unsigned int root = (layout->layers[layer]) ? layout->layers[layer] : document->html;
    unsigned int node = root;

    while (node)
    {

        struct layout_box *box = &layout->boxes[node];
        struct css_style *style = &layout->styles[node];

        if (document->nodes[node].type == HTML_NODE_ELEMENT && layout->layer[node] == layer && box->placed && !style->hidden)
        {

            setclip(canvas, layout, node);

            if (style->display != CSS_DISPLAY_INLINE && style->shadow)
                paintshadow(canvas, box, style);

            if (style->display != CSS_DISPLAY_INLINE && layout_findlegend(layout, node))
                paintfieldset(canvas, layout, node, box, style, &layout->boxes[layout_findlegend(layout, node)]);
            else if (style->display != CSS_DISPLAY_INLINE && layout->mask[node])
                paintmasked(canvas, layout, node, box, style, node != canvasnode(layout));
            else if (style->display == CSS_DISPLAY_TABLE && layout_tabletop(layout, node) != box->y)
                painttable(canvas, layout, node, box, style);
            else if (style->display != CSS_DISPLAY_INLINE)
                paintbox(canvas, layout, node, box, style, node != canvasnode(layout));

            if ((document->nodes[node].tag == HTML_TAG_INPUT || document->nodes[node].tag == HTML_TAG_SELECT || isgauge(document, node)) && !style->appearance && style->display != CSS_DISPLAY_INLINE)
                paintcontrol(canvas, layout, node, box, style);

            if (document->nodes[node].tag == HTML_TAG_IMG || document->nodes[node].tag == HTML_TAG_SVG || document->nodes[node].tag == HTML_TAG_CANVAS)
            {

                struct layout_picture *picture = (layout->picture[node]) ? &layout->pictures[layout->picture[node] - 1] : 0;
                struct paint_area area = paint_getcontent(layout, node);

                struct corners corners = getcorners(style, box);

                if (picture && picture->columns && canvas->heap)
                {

                    struct paint_area dest;

                    fitpicture(picture, style, &area, &dest);
                    paintpicture(canvas, picture, &dest, &area, box, &corners, style->opacity);

                }
                else if (document->nodes[node].tag == HTML_TAG_IMG && !layout_brokenmode(layout, node))
                    paintplaceholder(canvas, box);

            }

        }

        node = html_next(document, node, root);

    }

}

static void paintdashes(struct paint_canvas *canvas, int x, int y, int w, int h, unsigned int color, unsigned int outlinestyle)
{

    int thickness = (w < h) ? w : h;
    int length = (w < h) ? h : w;
    int step = (outlinestyle == CSS_DECORATIONSTYLE_DOTTED + 1) ? thickness * 2 : thickness * 3;
    int dash = (outlinestyle == CSS_DECORATIONSTYLE_DOTTED + 1) ? thickness : thickness * 2;
    int i;

    if (outlinestyle != CSS_DECORATIONSTYLE_DOTTED + 1 && outlinestyle != CSS_DECORATIONSTYLE_DASHED + 1)
    {

        fill(canvas, x, y, w, h, color);

        return;

    }

    for (i = 0; i < length; i += step)
    {

        if (w < h)
            fill(canvas, x, y + i, w, min(dash, length - i), color);
        else
            fill(canvas, x + i, y, min(dash, length - i), h, color);

    }

}

static void paintring(struct paint_canvas *canvas, int x, int y, int w, int h, int width, unsigned int color, unsigned int outlinestyle)
{

    paintdashes(canvas, x, y, w, width, color, outlinestyle);
    paintdashes(canvas, x, y + h - width, w, width, color, outlinestyle);
    paintdashes(canvas, x, y + width, width, h - width * 2, color, outlinestyle);
    paintdashes(canvas, x + w - width, y + width, width, h - width * 2, color, outlinestyle);

}

static void paintoutline(struct paint_canvas *canvas, struct layout_box *box, struct css_style *style)
{

    int width = style->outlinewidth;
    int x = box->x - style->outlineoffset - width;
    int y = box->y - style->outlineoffset - width;
    int w = box->w + (style->outlineoffset + width) * 2;
    int h = box->h + (style->outlineoffset + width) * 2;
    unsigned int color = fade(style->outlinecolor, style->opacity);

    if (style->outlinestyle == CSS_DECORATIONSTYLE_DOUBLE + 1 && width >= 3)
    {

        int line = (width + 1) / 3;
        int inset = width - line;

        paintring(canvas, x, y, w, h, line, color, CSS_DECORATIONSTYLE_SOLID + 1);
        paintring(canvas, x + inset, y + inset, w - inset * 2, h - inset * 2, line, color, CSS_DECORATIONSTYLE_SOLID + 1);

        return;

    }

    paintring(canvas, x, y, w, h, width, color, style->outlinestyle);

}

static void paintoutlines(struct paint_canvas *canvas, struct layout *layout, unsigned int layer)
{

    struct html_document *document = layout->document;
    unsigned int root = (layout->layers[layer]) ? layout->layers[layer] : document->html;
    unsigned int node = root;

    while (node)
    {

        struct layout_box *box = &layout->boxes[node];
        struct css_style *style = &layout->styles[node];

        if (document->nodes[node].type == HTML_NODE_ELEMENT && layout->layer[node] == layer && box->placed && !style->hidden && style->outlinestyle && style->outlinewidth && style->display != CSS_DISPLAY_INLINE)
        {

            setclip(canvas, layout, node);
            paintoutline(canvas, box, style);

        }

        node = html_next(document, node, root);

    }

}

static void paintlayer(struct paint_canvas *canvas, struct layout *layout, unsigned int layer)
{

    unsigned int j;

    paintboxes(canvas, layout, layer);

    for (j = layout->layerstart[layer]; j < layout->layerstart[layer + 1]; j++)
    {

        setclip(canvas, layout, layout->fragments[layout->layerfragments[j]].node);
        paintinlines(canvas, layout, layout->layerfragments[j]);

    }

    for (j = layout->layerstart[layer]; j < layout->layerstart[layer + 1]; j++)
    {

        setclip(canvas, layout, layout->fragments[layout->layerfragments[j]].node);
        paintfragment(canvas, layout, &layout->fragments[layout->layerfragments[j]]);

    }

    paintoutlines(canvas, layout, layer);

}

static void bounds(int *edges, int x, int y)
{

    edges[0] = min(edges[0], x);
    edges[1] = min(edges[1], y);
    edges[2] = max(edges[2], x);
    edges[3] = max(edges[3], y);

}

static unsigned int painttransformed(struct paint_canvas *canvas, struct layout *layout, unsigned int layer)
{

    unsigned int root = layout->layers[layer];
    struct layout_box *box = &layout->boxes[root];
    struct css_style *style = &layout->styles[root];
    short *m = style->matrix;
    int determinant = (m[0] * m[3] - m[1] * m[2]) / 1000;
    struct paint_canvas flat;
    int ox;
    int oy;
    int edges[4];
    int x;
    int y;

    flat.width = min((int)canvas->width, box->x + box->w);
    flat.height = box->h;
    flat.top = box->y;
    flat.heap = canvas->heap;
    flat.pixels = canvas->scratch;
    flat.scratch = 0;
    flat.scratchsize = 0;

    if (!canvas->scratch || !determinant || box->x < 0 || box->w <= 0 || box->h <= 0 || (unsigned int)(flat.width * flat.height) > canvas->scratchsize)
        return 0;

    buffer_clear(canvas->scratch, flat.width * flat.height * 4);
    paintlayer(&flat, layout, layer);

    ox = box->x + paintlength(&style->origin[0], box->w);
    oy = box->y + paintlength(&style->origin[1], box->h);
    edges[0] = edges[1] = 0x7FFFFFFF;
    edges[2] = edges[3] = -0x7FFFFFFF;

    bounds(edges, ox + (m[0] * (box->x - ox) + m[2] * (box->y - oy)) / 1000, oy + (m[1] * (box->x - ox) + m[3] * (box->y - oy)) / 1000);
    bounds(edges, ox + (m[0] * (box->x + box->w - ox) + m[2] * (box->y - oy)) / 1000, oy + (m[1] * (box->x + box->w - ox) + m[3] * (box->y - oy)) / 1000);
    bounds(edges, ox + (m[0] * (box->x - ox) + m[2] * (box->y + box->h - oy)) / 1000, oy + (m[1] * (box->x - ox) + m[3] * (box->y + box->h - oy)) / 1000);
    bounds(edges, ox + (m[0] * (box->x + box->w - ox) + m[2] * (box->y + box->h - oy)) / 1000, oy + (m[1] * (box->x + box->w - ox) + m[3] * (box->y + box->h - oy)) / 1000);
    setclip(canvas, layout, root);

    for (y = max(edges[1], canvas->cliptop); y <= edges[3] && y < canvas->clipbottom; y++)
    {

        unsigned int *row = canvas->pixels + (y - canvas->top) * canvas->width;

        for (x = max(edges[0], canvas->clipleft); x <= edges[2] && x < canvas->clipright; x++)
        {

            int dx = x - ox;
            int dy = y - oy;
            int sx = ox + (m[3] * dx - m[2] * dy) / determinant;
            int sy = oy + (m[0] * dy - m[1] * dx) / determinant;
            unsigned int color;

            if (sx < box->x || sx >= flat.width || sy < box->y || sy >= box->y + box->h)
                continue;

            color = canvas->scratch[(sy - box->y) * flat.width + sx];

            if ((color >> 24) == 0xFF)
                row[x] = color;
            else if (color >> 24)
                row[x] = blend(row[x], color);

        }

    }

    return 1;

}

void paint_document(struct paint_canvas *canvas, struct layout *layout)
{

    unsigned int node = canvasnode(layout);
    unsigned int i;

    setclip(canvas, layout, 0);
    fill(canvas, 0, canvas->top, canvas->width, canvas->height, paint_getbackground(layout));

    if (node && layout->styles[node].gradient && layout->document->html)
    {

        struct layout_box *html = &layout->boxes[layout->document->html];
        struct layout_box area;
        struct corners square;

        buffer_clear(&square, sizeof (struct corners));

        area.x = html->x;
        area.y = html->y;
        area.w = html->w;
        area.h = (html->h > layout->viewheight) ? html->h : layout->viewheight;

        for (i = (layout->styles[node].gradientlayers) ? layout->styles[node].gradientlayers : 1; i > 0; i--)
            paintgradient(canvas, &layout->gradients[layout->styles[node].gradient + i - 2], &area, &square, layout->styles[node].opacity);

    }

    for (i = 0; i < layout->layercount; i++)
    {

        if (layout->layers[i] && layout->styles[layout->layers[i]].turned && painttransformed(canvas, layout, i))
            continue;

        paintlayer(canvas, layout, i);

    }

}

