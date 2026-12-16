#include "bolha.h"

#include <cmath>

namespace telas {

void bolha(uint16_t* quadro, int w, const uint16_t* rosto, int lado, int x, int y, float aro) {
    const float r = float(lado) / 2, dentro = r - aro;
    const int x0 = x - lado / 2, y0 = y - lado / 2;
    const auto misturar = [](uint16_t a, uint16_t b, float k) {  // k = quanto de b
        a = uint16_t(a << 8 | a >> 8), b = uint16_t(b << 8 | b >> 8);
        const int f = int(k * 32);
        const uint32_t A = (a | uint32_t(a) << 16) & 0x07E0F81Fu, B = (b | uint32_t(b) << 16) & 0x07E0F81Fu;
        const uint32_t s = ((A * uint32_t(32 - f) + B * uint32_t(f)) >> 5) & 0x07E0F81Fu;
        const uint16_t v = uint16_t(s | s >> 16);
        return uint16_t(v << 8 | v >> 8);
    };
    for (int j = y0 < 0 ? -y0 : 0; j < lado && y0 + j < w; j++) {
        const float dy = float(j) + .5f - r, dentro2 = (dentro - 1) * (dentro - 1);
        uint16_t* para = quadro + (y0 + j) * w + x0;
        const uint16_t* de = rosto + j * lado;
        for (int i = x0 < 0 ? -x0 : 0; i < lado && x0 + i < w; i++) {
            const float dx = float(i) + .5f - r, d2 = dx * dx + dy * dy;
            if (d2 < dentro2) {
                para[i] = de[i];
                continue;
            }
            if (d2 > r * r) continue;
            const float d = std::sqrt(d2);
            if (d < dentro) para[i] = misturar(de[i], 0xFFFF, d - dentro + 1);
            else para[i] = misturar(para[i], 0xFFFF, std::fmin(1.f, r - d));
        }
    }
}

}  // namespace telas
