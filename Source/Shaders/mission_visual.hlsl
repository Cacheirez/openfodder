// GPL-3.0-or-later. Integer reads of an already composed/validated visual image.
// Binding follows SDL_GPU fragment storage-buffer ordering (no samplers).
ByteAddressBuffer image : register(t0, space2);
uint word(uint n) { return image.Load(n * 4); }
// Match SDL 3.4's shipped DXIL vertex signature (its generated ABI differs
// from the readable source semantics): TEXCOORD0, then SV_POSITION.
struct PixelInput { float4 color : TEXCOORD0; float4 position : SV_Position; };
float4 main(PixelInput input) : SV_Target0
{
    uint x = uint(input.position.x), y = uint(input.position.y);
    if (x >= word(3) || y >= word(4)) return float4(0, 0, 0, 1);
    uint cx = word(10) + x * 4, cy = word(11) + y * 4;
    if (!word(cx + 3) || !word(cy + 3)) return float4(0, 0, 0, 1);
    uint source = word(cy) * word(0) + word(cx);
    uint target = word(cy + 1) * word(0) + word(cx + 1);
    uint code = word(word(8) + target), rgb;
    if (code) {
        uint index = (word(word(6) + source) & ((code >> 8) & 255)) | (code & 255);
        rgb = index && index < 255 ? word(word(9) + index) : 0;
    } else {
        uint cell = word(word(7) + source);
        [branch] if (cell != 0) {
            rgb = word(cell + word(cy + 2) * word(2) + word(cx + 2));
        } else {
            rgb = word(word(5) + source);
        }
    }
    return float4(float3((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255) / 255.0, 1);
}
