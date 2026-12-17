#include "CampusItemDesign.h"
#include <fstream>
#include <iostream>
using namespace nl;
using namespace nl::itemart;

struct Render {
    struct Vertex {
        double x, y, d;
    };

    int width, height;
    double scale;
    std::vector<uint32_t> canvas;
    std::vector<double> depth;
    P centre, r, u, w;

    Render(int nx, int ny, double size, P eye, P at)
        : width(nx), height(ny), scale(nx / size), canvas(nx * ny, 0x233747), depth(nx * ny, -1.e8),
          centre(at) {
        w = eye.unit();
        r = Z.cross(w).unit();
        u = w.cross(r);
    }

    Vertex project(P p) const {
        const auto q = p - centre;
        return {width * .5 + scale * q.dot(r), height * .5 - scale * q.dot(u), q.dot(w)};
    }

    static uint32_t blend(uint32_t color, uint32_t base, double light, double alpha) {
        uint32_t rgb = 0;
        for (int shift : {0, 8, 16}) {
            const double value =
                ((color >> shift) & 255) * light * alpha + ((base >> shift) & 255) * (1. - alpha);
            rgb |= uint32_t(clamp(value, 0, 255)) << shift;
        }
        return rgb;
    }

    void draw(const Mesh& m, P pos = {}, double alpha = 1., bool flat = false) {
        for (size_t k = 0; k < m.index.size(); k += 3) {
            const auto id = m.index[k];
            auto p = [&](uint32_t i) {
                return P{m.xyz[i * 3], -m.xyz[i * 3 + 2], m.xyz[i * 3 + 1]} + pos;
            };
            const auto a = p(id), b = p(m.index[k + 1]), c = p(m.index[k + 2]);
            const auto normal = (b - a).cross(c - a).unit();
            const double lum = flat ? 1. : .66 + .34 * std::abs(normal.dot(P{.25, .56, .785}.unit()));
            const auto v0 = project(a), v1 = project(b), v2 = project(c);
            const double ax = v1.x - v0.x, ay = v1.y - v0.y, bx = v2.x - v0.x, by = v2.y - v0.y,
                         det = ax * by - ay * bx;
            if (std::abs(det) < 1.e-7)
                continue;
            const uint32_t rgb = (m.color[id * 4] << 16) + (m.color[id * 4 + 1] << 8) + m.color[id * 4 + 2];
            const int i0 = std::max(0, int(std::min({v0.x, v1.x, v2.x})));
            const int i1 = std::min(width - 1, int(std::max({v0.x, v1.x, v2.x})));
            const int j0 = std::max(0, int(std::min({v0.y, v1.y, v2.y})));
            const int j1 = std::min(height - 1, int(std::max({v0.y, v1.y, v2.y})));
            for (int j = j0; j <= j1; ++j)
                for (int i = i0; i <= i1; ++i) {
                    const double x = i + .5 - v0.x, y = j + .5 - v0.y;
                    const double s = (x * by - y * bx) / det, t = (y * ax - x * ay) / det;
                    if (s < 0 || t < 0 || s + t > 1.)
                        continue;
                    const double d = v0.d + s * (v1.d - v0.d) + t * (v2.d - v0.d);
                    const auto z = j * width + i;
                    if (d < depth[z] - 1.e-5)
                        continue;
                    if (alpha == 1.)
                        depth[z] = d;
                    canvas[z] = blend(rgb, canvas[z], lum, alpha);
                }
        }
    }

    void save(const char* name) {
        std::ofstream file(std::string(".work/itemart-tests/") + name + ".bmp", std::ios::binary);
        auto out = [&](uint32_t i, int sz = 4) {
            file.write(reinterpret_cast<const char*>(&i), sz);
        };
        file << "BM";
        out(54 + width * height * 4);
        out(0);
        out(54);
        out(40);
        out(width);
        out(-height);
        out(1, 2);
        out(32, 2);
        out(0);
        out(width * height * 4);
        out(3780);
        out(3780);
        out(0);
        out(0);
        file.write(reinterpret_cast<const char*>(canvas.data()), canvas.size() * 4);
    }
};

static int checks = 0, errors = 0;

static void verify(bool flag, int line) {
    ++checks;
    if (!flag && ++errors < 9)
        std::cerr << "FAIL " << line << "\n";
}

#define ensureGood(q) verify((q), __LINE__)

int main() {
    constexpr int w = 287, h = 346;
    Render sheet(w * 3, h * 3, 1., {.2, 1., .2}, {});
    for (int j = 0; j < 9; ++j) {
        const int id = j == 8 ? 4 : j + 1;
        Model item;
        item.build(id, j == 8);
        P lo{100., 100., 100.}, hi{-100., -100., -100.};
        for (const auto* m : {&item.body, &item.trim, &item.light, &item.mobile}) {
            ensureGood(m->index.size() % 3 == 0);
            ensureGood(m->norm.size() == m->xyz.size() && m->norm.size() == m->count() * 3 &&
                       m->uv.size() == m->count() * 2);
            for (uint32_t i = 0; i < m->count(); ++i) {
                const P n{m->norm[3 * i], m->norm[3 * i + 1], m->norm[3 * i + 2]};
                ensureGood(std::abs(n.len() - 1.) < .0001);
                P p{m->xyz[3 * i], -m->xyz[3 * i + 2], m->xyz[3 * i + 1]};
                if (m == &item.mobile)
                    p = p + item.pivot * .01;
                lo = {std::min(p.x, lo.x), std::min(p.y, lo.y), std::min(p.z, lo.z)};
                hi = {std::max(p.x, hi.x), std::max(p.y, hi.y), std::max(p.z, hi.z)};
            }
            for (size_t k = 0; k < m->index.size(); k += 3) {
                auto pt = [&](int a) {
                    const auto i = m->index[k + a];
                    ensureGood(i < m->count());
                    return P{m->xyz[3 * i], -m->xyz[3 * i + 2], m->xyz[3 * i + 1]};
                };
                const auto a = pt(0), b = pt(1), c = pt(2);
                ensureGood((b - a).cross(c - a).len() > 1.e-11);
            }
        }
        ensureGood(item.triangles() < 12500 && item.triangles() > 250);
        const auto size = hi - lo;
        std::cout << id << " " << item.triangles() << " tris " << size.x << " x " << size.y << " x " << size.z
                  << " m\n";
        const double diameter = std::max({size.x + .21 * size.y, size.z * w / h + .147 * size.y, .28});
        Render b(w, h, diameter * 1.125, {.264, 1., id == 4 ? .472 : .135}, (lo + hi) * .5);
        b.draw(item.body);
        b.draw(item.trim);
        b.draw(item.light, {}, 1., true);
        b.draw(item.mobile, item.pivot * .01);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                sheet.canvas[(y + j / 3 * h) * sheet.width + x + j % 3 * w] =
                    x < 2 || y < 2 ? 0x526575 : b.canvas[y * w + x];
    }
    sheet.save("items");
    std::cout << checks << " checks " << errors << " errors\n";
    return errors ? 1 : 0;
}
