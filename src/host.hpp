#pragma once

struct ID3D11Device;

namespace aster {
bool initialize(ID3D11Device* device);
void frame();
void systemMotion(bool reduced);
bool escape();
bool closeRequested();
void shutdown();
}
