/* gfx_poly.c — a polygon filled, with GFX_FILL: gfx_poly (gfx.h), in
   GFX_POLY_BANK (default GFX_FILL_BANK) with the fill helpers it paints
   with. Part of x16-kit (MIT licence; see README.md). From X16 Logo's
   prims/fill.c (FILLED's fill, .POLYEND).

   The fill is by rows, even-odd: on each row, where the edges cross it,
   sorted, and the spans between pairs of crossings. An edge counts from
   its top row to just above its bottom one, so a corner where two edges
   meet counts once (an outline drawn after covers the rows that
   leaves). The points, and the list of edges sorted by their top row,
   are the program's (X16 Logo: its evaluator stack, src/gfx_config.h),
   or these arrays: gfx_poly_x and gfx_poly_y, GFX_POLY_POINTS of them. */
#include "gfx_place.h"
#if defined(GFX_FILL)
#if defined(__mos__) && defined(GFX_POLY_BANK)
GFX_PLACE(GFX_POLY_BANK)
#elif defined(__mos__) && defined(GFX_FILL_BANK)
GFX_PLACE(GFX_FILL_BANK)
#endif

#include "gfx.h"

#if !defined(GFX_POLY_X)
int16_t gfx_poly_x[GFX_POLY_POINTS], gfx_poly_y[GFX_POLY_POINTS];
#define GFX_POLY_X(i) gfx_poly_x[i]
#define GFX_POLY_Y(i) gfx_poly_y[i]
#endif
#if !defined(GFX_POLY_EDGE_ADD)
static uint16_t edges[GFX_POLY_POINTS], n_edges;
#define GFX_POLY_EDGES_MARK (n_edges = 0)
#define GFX_POLY_EDGE_ADD(e) (edges[n_edges++] = (e))
#define GFX_POLY_EDGE(k) edges[k]
#define GFX_POLY_EDGE_SET(k, e) (edges[k] = (e))
#define GFX_POLY_EDGES_DROP() ((void)0)
#endif
/* the edges crossing the rows being filled, and one row's crossings */
#define MAX_ACTIVE 128
#define MAX_CROSS 128
#if !defined(GFX_POLY_ACTIVE)
static uint16_t poly_active[MAX_ACTIVE];
static int16_t poly_cross[MAX_CROSS];
#define GFX_POLY_ACTIVE poly_active
#define GFX_POLY_CROSS poly_cross
#endif
#if !defined(GFX_SDIV32)
#define GFX_SDIV32(a, b) ((int32_t)(a) / (int32_t)(b)) /* (resident helpers: a program may give its own) */
#endif

static uint16_t npts;

/* the store, each read in one place (a program's may be calls) */
static int16_t pt_x(uint16_t i) { return GFX_POLY_X(i); }
static int16_t pt_y(uint16_t i) { return GFX_POLY_Y(i); }

/* edge e runs from point e - 1 (the last point, for edge 0) to point e */
static uint16_t edge_from(uint16_t e) { return e ? e - 1 : npts - 1; }

/* an edge's top row (its smaller y) */
static int16_t edge_top(uint16_t e)
{
    int16_t ya = pt_y(edge_from(e)), yb = pt_y(e);
    return ya < yb ? ya : yb;
}

/* where edge e crosses row y, or -32768 if it doesn't: from its top row
   to just above its bottom one, so where two edges meet counts once */
static int16_t edge_x(uint16_t e, int16_t y)
{
    uint16_t a = edge_from(e);
    int16_t xa = pt_x(a), ya = pt_y(a), xb = pt_x(e), yb = pt_y(e);
    if (!((ya <= y && y < yb) || (yb <= y && y < ya)))
        return -32768;
    return (int16_t)(xa + GFX_SDIV32((int32_t)(xb - xa) * (y - ya), yb - ya));
}

void gfx_poly(uint16_t n, uint8_t pen)
{
    uint16_t *const active = (uint16_t *)GFX_POLY_ACTIVE;
    int16_t *const cross = (int16_t *)GFX_POLY_CROSS;
    npts = n;
    /* the edges that aren't flat (a flat one crosses no row), sorted by
       top row (Shell sort) */
    GFX_POLY_EDGES_MARK;
    uint16_t m = 0;
    for (uint16_t e = 0; e < n; ++e)
        if (pt_y(edge_from(e)) != pt_y(e)) {
            GFX_POLY_EDGE_ADD(e);
            ++m;
        }
    static const uint16_t gaps[] = {701, 301, 132, 57, 23, 10, 4, 1};
    for (uint8_t g = 0; g < sizeof gaps / sizeof gaps[0]; ++g) {
        uint16_t gap = gaps[g];
        for (uint16_t i = gap; i < m; ++i) {
            uint16_t v = GFX_POLY_EDGE(i);
            int16_t key = edge_top(v);
            uint16_t j = i;
            while (j >= gap && edge_top(GFX_POLY_EDGE(j - gap)) > key) {
                GFX_POLY_EDGE_SET(j, GFX_POLY_EDGE(j - gap));
                j -= gap;
            }
            GFX_POLY_EDGE_SET(j, v);
        }
    }

    /* row by row, top to bottom: take in the edges that start by this
       row, drop those that have ended, and fill between pairs of
       crossings, left to right (even-odd) */
    int16_t h = (int16_t)gfx_height();
    uint16_t next = 0; /* the next edge to take in */
    uint8_t nact = 0;  /* edges in active[] */
    int16_t y0 = m ? edge_top(GFX_POLY_EDGE(0)) : h;
    if (y0 < 0)
        y0 = 0; /* edges above the screen are taken in on row 0 */
    for (int16_t y = y0; y < h; ++y) {
        while (next < m) {
            uint16_t e = GFX_POLY_EDGE(next);
            if (edge_top(e) > y)
                break;
            if (nact < MAX_ACTIVE)
                active[nact++] = e;
            ++next;
        }
        if (!nact && next == m)
            break; /* no edges left */
        uint8_t k = 0;
        for (uint8_t i = 0; i < nact;) {
            int16_t x = edge_x(active[i], y);
            if (x == -32768) { /* ended (it started by this row) */
                active[i] = active[--nact];
                continue;
            }
            if (k < MAX_CROSS) {
                uint8_t j = k++; /* insert, keeping them sorted */
                while (j > 0 && cross[j - 1] > x) {
                    cross[j] = cross[j - 1];
                    --j;
                }
                cross[j] = x;
            }
            ++i;
        }
        for (uint8_t j = 0; j + 1 < k; j += 2)
            gfx_span(cross[j], cross[j + 1], y, pen);
    }
    GFX_POLY_EDGES_DROP();
}
#endif
