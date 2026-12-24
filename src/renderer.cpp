#include "renderer.hpp"
#include <imgui_impl_dx11.h>
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <algorithm>
#include <array>
#include <wincodec.h>
#include <vector>
#include <cmath>

namespace aster::gfx {
namespace {
using Microsoft::WRL::ComPtr;
struct Resource { BYTE* data=nullptr; DWORD size=0; };
struct Glyph { ImVec2 half,a,b; };
constexpr float density=4;
std::array<Glyph,IconCount> glyphs{};
ComPtr<ID3D11PixelShader> textShader,fxShader;
ComPtr<ID3D11SamplerState> textSampler;
ComPtr<ID3D11ShaderResourceView> background,frostedBackground;
ImFont* fontsByWeight[2]{};
constexpr char textSource[] = R"hlsl(
Texture2D image : register(t0);
SamplerState linearSampler : register(s0);

float4 main(float4 position : SV_POSITION, float4 color : COLOR0, float2 uv : TEXCOORD0) : SV_Target {
    uint w,h;
    image.GetDimensions(w,h);
    // Only the supersampled font atlas needs coverage integration.
    [branch] if (w!=2048) return color * image.SampleLevel(linearSampler,uv,0);
    float2 dx = ddx(uv);
    float2 dy = ddy(uv);
    // ImGui solid primitives share a white texel. Baked strokes use a single V row.
    float2 footprint = abs(dx) + abs(dy);
    [branch] if (footprint.y == 0) {
        if (footprint.x == 0)
            return color;
        return color * image.SampleLevel(linearSampler, uv, 0);
    }

    float4 total = 0;
    [unroll] for (int y = 0; y < 4; ++y) {
        [unroll] for (int x = 0; x < 4; ++x) {
            float2 p = uv + (x - 1.5) * (dx * 0.25) + (y - 1.5) * (dy * 0.25);
            total += image.SampleLevel(linearSampler, p, 0);
        }
    }
    float4 texel = total * (1.0 / 16.0);
    // Correct coverage only, leaving vertex opacity and RGB gradients intact.
    texel.a = pow(saturate(texel.a), 0.90);
    return texel * color;
}
)hlsl";

bool createTextShader(ID3D11Device* device) {
    ComPtr<ID3DBlob> code, errors;
    if (FAILED(D3DCompile(textSource, sizeof(textSource) - 1, "Aster text", nullptr, nullptr,
                          "main", "ps_4_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &errors))) {
        if (errors)
            OutputDebugStringA(static_cast<const char*>(errors->GetBufferPointer()));
        return false;
    }
    // stb packs glyph padding at the top and left. A transparent border also
    // protects glyphs at the rightmost and bottommost edges of the atlas.
    D3D11_SAMPLER_DESC sampler{};
    sampler.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sampler.AddressU = sampler.AddressV = sampler.AddressW = D3D11_TEXTURE_ADDRESS_BORDER;
    sampler.BorderColor[0] = sampler.BorderColor[1] = sampler.BorderColor[2] = 1.f;
    sampler.ComparisonFunc = D3D11_COMPARISON_NEVER;
    sampler.MaxAnisotropy = 1;
    sampler.MaxLOD = D3D11_FLOAT32_MAX;
    return SUCCEEDED(device->CreatePixelShader(code->GetBufferPointer(), code->GetBufferSize(),
                                                nullptr, &textShader)) &&
           SUCCEEDED(device->CreateSamplerState(&sampler, &textSampler));
}

void bindTextShader(const ImDrawList*, const ImDrawCmd*) {
    auto* state = static_cast<ImGui_ImplDX11_RenderState*>(ImGui::GetPlatformIO().Renderer_RenderState);
    state->DeviceContext->PSSetShader(textShader.Get(), nullptr, 0);
    state->DeviceContext->PSSetSamplers(0, 1, textSampler.GetAddressOf());
}

Resource resource(WORD id) {
    const HRSRC info = FindResourceW(nullptr, MAKEINTRESOURCEW(id), RT_RCDATA);
    if (!info)
        return {};
    const HGLOBAL handle = LoadResource(nullptr, info);
    if (!handle)
        return {};
    return {static_cast<BYTE*>(LockResource(handle)), SizeofResource(nullptr, info)};
}



bool fonts() {
    auto* atlas=ImGui::GetIO().Fonts;
    atlas->TexDesiredWidth=2048;
    atlas->TexGlyphPadding=10;
    auto add=[&](WORD id,const ImWchar* range) -> ImFont* {
        auto bytes=resource(id);
        if (!bytes.data || !bytes.size || bytes.size>INT_MAX) return nullptr;
        ImFontConfig cfg;
        cfg.OversampleH=cfg.OversampleV=1;
        cfg.FontDataOwnedByAtlas=false;
        cfg.RasterizerDensity=density;
        return atlas->AddFontFromMemoryTTF(bytes.data,static_cast<int>(bytes.size),16.f,&cfg,range);
    };
    static constexpr ImWchar range[]{0xe000,0xe000+IconCount-1,0};
    fontsByWeight[0]=add(101,nullptr);
    fontsByWeight[1]=add(103,nullptr);
    ImFont* symbols=add(102,range);
    if (!fontsByWeight[0] || !fontsByWeight[1] || !symbols || !atlas->Build()) return false;
    const float u=3*atlas->TexUvScale.x,v=3*atlas->TexUvScale.y;
    for (auto* face:fontsByWeight) for (auto& g:face->Glyphs) {
        if (!g.Visible) continue;
        // Include transparent padding when integrating fractional glyph edges.
        g.X0-=3/density;g.X1+=3/density;g.Y0-=3/density;g.Y1+=3/density;
        g.U0-=u;g.U1+=u;g.V0-=v;g.V1+=v;
    }
    for (auto& g:fontsByWeight[0]->Glyphs) {
        g.AdvanceX*=.957f;
        fontsByWeight[0]->IndexAdvanceX[g.Codepoint]=g.AdvanceX;
    }
    for (size_t i=0;i<glyphs.size();++i) {
        const auto* g=symbols->FindGlyphNoFallback(static_cast<ImWchar>(0xe000+i));
        if (!g || !g->Visible) return false;
        const float w=g->X1-g->X0,h=g->Y1-g->Y0;
        const float f=.5f/std::max(w,h);
        glyphs[i]={{(w+6/density)*f,(h+6/density)*f},{g->U0-u,g->V0-v},{g->U1+u,g->V1+v}};
    }
    return true;
}

bool loadBackground(ID3D11Device* device) {
    auto jpg=resource(104);
    ComPtr<IWICImagingFactory> factory;
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapDecoder> decoder;
    ComPtr<IWICBitmapFrameDecode> src;
    ComPtr<IWICFormatConverter> rgba;
    UINT w=0,h=0;
    if (!jpg.data || FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(&factory))) || FAILED(factory->CreateStream(&stream)) ||
        FAILED(stream->InitializeFromMemory(jpg.data,jpg.size)) ||
        FAILED(factory->CreateDecoderFromStream(stream.Get(),nullptr,WICDecodeMetadataCacheOnLoad,&decoder)) ||
        FAILED(decoder->GetFrame(0,&src)) || FAILED(factory->CreateFormatConverter(&rgba)) ||
        FAILED(rgba->Initialize(src.Get(),GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,
            nullptr,0,WICBitmapPaletteTypeCustom)) || FAILED(rgba->GetSize(&w,&h)) ||
        w!=1920 || h!=1080) return false;
    std::vector<BYTE> pixels(w*h*4);
    if (FAILED(rgba->CopyPixels(nullptr,w*4,w*h*4,pixels.data()))) return false;

    D3D11_TEXTURE2D_DESC t{};
    t.Width=w; t.Height=h; t.ArraySize=t.MipLevels=t.SampleDesc.Count=1;
    t.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
    t.Usage=D3D11_USAGE_IMMUTABLE;
    t.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    // Filter the fixed landscape once in scene coordinates. Moving glass samples
    // the appropriate part of this image without a per-frame screen copy.
    constexpr int stride=8;
    constexpr int cols=1920/stride,rows=1080/stride;
    std::vector<BYTE> soft(cols*rows*4,255),temp(soft);
    for(int y=0;y<rows;y++) for(int x=0;x<cols;x++) {
        int channels[3]{};
        for(int j=0;j<stride;j++) for(int i=0;i<stride;i++) {
            auto* p=pixels.data()+4*((y*stride+j)*w+x*stride+i);
            for(int k=0;k<3;k++) channels[k]+=p[k];
        }
        for(int k=0;k<3;k++) soft[(y*cols+x)*4+k]=BYTE(channels[k]/(stride*stride));
    }
    constexpr int kernel[]={1,4,6,4,1};
    for(int pass=0;pass<4;pass++) {
        for(int y=0;y<rows;y++) for(int x=0;x<cols;x++) for(int k=0;k<3;k++) {
            int v=0;
            for(int i=-2;i<=2;i++) {
                int xx=pass%2?x:std::clamp(x+i,0,cols-1);
                int yy=pass%2?std::clamp(y+i,0,rows-1):y;
                v+=kernel[i+2]*soft[(yy*cols+xx)*4+k];
            }
            temp[(y*cols+x)*4+k]=BYTE((v+8)/16);
        }
        temp.swap(soft);
    }
    // Preserve cloud detail in the luminance while limiting the photo's blue
    // cast. The per-theme glass filter is applied when the texture is drawn.
    for(size_t i=0;i<soft.size();i+=4) {
        int light=(54*soft[i]+183*soft[i+1]+19*soft[i+2]+128)/256;
        for(int k=0;k<3;k++) soft[i+k]=BYTE((3*light+soft[i+k]+2)/4);
    }
    auto blurDesc=t;
    blurDesc.Width=cols; blurDesc.Height=rows;
    D3D11_SUBRESOURCE_DATA blurred{soft.data(),cols*4,0};
    ComPtr<ID3D11Texture2D> glassTexture;
    if (FAILED(device->CreateTexture2D(&blurDesc,&blurred,&glassTexture)) ||
        FAILED(device->CreateShaderResourceView(glassTexture.Get(),nullptr,&frostedBackground))) return false;
    D3D11_SUBRESOURCE_DATA data{pixels.data(),w*4,0};
    ComPtr<ID3D11Texture2D> texture;
    return SUCCEEDED(device->CreateTexture2D(&t,&data,&texture)) &&
           SUCCEEDED(device->CreateShaderResourceView(texture.Get(),nullptr,&background));
}

// Snapshots are taken between ImGui batches, so neither effect needs CPU readback.
struct Snapshot {
    ComPtr<ID3D11Texture2D> image;
    ComPtr<ID3D11ShaderResourceView> view;
    UINT width=0,height=0;
    ImVec4 args{};
};
Snapshot frosted,previous,overlay;
ComPtr<ID3D11Buffer> params;
ComPtr<ID3D11Device> gpu;
constexpr char effects[]=R"(
Texture2D tex : register(t0);
SamplerState samp : register(s0);
cbuffer Fx : register(b0) {float4 args;};
float4 main(float4 p:SV_Position,float4 col:COLOR0,float2 uv:TEXCOORD0):SV_Target {
    if(args.w<0) {
        float mask = smoothstep(args.z-1.5,args.z+1.5,distance(args.xy,p.xy));
        return float4(tex.SampleLevel(samp,uv,0).rgb,mask);
    }
    // A four-tap tent on the mip pyramid softens high-contrast detail.
    float3 sum=0;
    sum+=tex.SampleLevel(samp,uv+args.xy,args.z).rgb;
    sum+=tex.SampleLevel(samp,uv-args.xy,args.z).rgb;
    sum+=tex.SampleLevel(samp,uv+float2(args.x,-args.y),args.z).rgb;
    sum+=tex.SampleLevel(samp,uv+float2(-args.x,args.y),args.z).rgb;
    float3 light=sum*.25;
    // Full-screen blur uses a 0..1 fade. Live panels use 2 to match the cached background.
    if (args.w>1) {
        float luminance=dot(light,float3(.2126,.7152,.0722));
        light=lerp(luminance.xxx,light,.25)*col.rgb;
    }
    return float4(light,saturate(args.w)*col.a);
})";
bool initFX() {
    ComPtr<ID3DBlob> code;
    D3D11_BUFFER_DESC desc{};
    desc.ByteWidth=sizeof(ImVec4);
    desc.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
    return SUCCEEDED(D3DCompile(effects,sizeof(effects)-1,nullptr,nullptr,nullptr,"main","ps_4_0",
        D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&code,nullptr)) &&
        SUCCEEDED(gpu->CreatePixelShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&fxShader)) &&
        SUCCEEDED(gpu->CreateBuffer(&desc,nullptr,&params));
}
bool prepare(Snapshot& s) {
    auto dim=ImGui::GetIO().DisplaySize;
    if (s.width==UINT(dim.x) && s.height==UINT(dim.y) && s.view) return true;
    D3D11_TEXTURE2D_DESC d{};
    d.Width=UINT(dim.x); d.Height=UINT(dim.y);
    d.ArraySize=d.MipLevels=d.SampleDesc.Count=1;
    d.Format=DXGI_FORMAT_B8G8R8A8_UNORM;
    d.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    if (&s!=&previous && d.Width>=16 && d.Height>=16) {
        d.MipLevels=(&s==&overlay)?5:4;
        d.BindFlags|=D3D11_BIND_RENDER_TARGET;
        d.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS;
    }
    s={};
    s.width=d.Width; s.height=d.Height;
    return SUCCEEDED(gpu->CreateTexture2D(&d,nullptr,&s.image)) &&
        SUCCEEDED(gpu->CreateShaderResourceView(s.image.Get(),nullptr,&s.view));
}
ID3D11DeviceContext* active() {
    return static_cast<ImGui_ImplDX11_RenderState*>(ImGui::GetPlatformIO().Renderer_RenderState)->DeviceContext;
}
void take(const ImDrawList*,const ImDrawCmd* command) {
    auto& s=*static_cast<Snapshot*>(command->UserCallbackData);
    ComPtr<ID3D11RenderTargetView> target;
    ComPtr<ID3D11Resource> buffer;
    active()->OMGetRenderTargets(1,&target,nullptr);
    target->GetResource(&buffer);
    active()->CopySubresourceRegion(s.image.Get(),0,0,0,0,buffer.Get(),0,nullptr);
    if (&s!=&previous && s.width>=16 && s.height>=16) active()->GenerateMips(s.view.Get());
}
void bindFX(const ImDrawList*,const ImDrawCmd* command) {
    const auto& s=*static_cast<Snapshot*>(command->UserCallbackData);
    auto ctx=active();
    ctx->UpdateSubresource(params.Get(),0,nullptr,&s.args,0,0);
    ctx->PSSetConstantBuffers(0,1,params.GetAddressOf());
    ctx->PSSetShader(fxShader.Get(),nullptr,0);
}
void composite(ImDrawList* list, Snapshot& s) {
    list->AddCallback(bindFX,&s);
    list->AddImage((ImTextureID)s.view.Get(),{},ImGui::GetIO().DisplaySize);
    list->AddCallback(bindTextShader,nullptr);
}
} // namespace
ImFont* font(bool bold) { return fontsByWeight[bold]; }
void icon(ImDrawList* list,Icon i,ImVec2 p,float size,ImU32 color) {
    const auto& g=glyphs[i];
    float x=g.half.x*size,y=g.half.y*size;
    list->PrimReserve(6,4);
    list->PrimRectUV({p.x-x,p.y-y},{p.x+x,p.y+y},g.a,g.b,color);
}
void begin(ImDrawList* list) {
    ImVec2 screen=ImGui::GetIO().DisplaySize;
    float scale=std::max(screen.x/1920,screen.y/1080);
    ImVec2 start{(screen.x-1920*scale)/2,(screen.y-1080*scale)/2};
    list->AddImage((ImTextureID)background.Get(),start,{screen.x-start.x,screen.y-start.y},{0,0},{1,1},IM_COL32_WHITE);
    list->AddCallback(bindTextShader,nullptr);
}
void glass(ImDrawList* list,ImVec2 a,ImVec2 b,float radius,ImU32 filter,bool live) {
    auto screen=ImGui::GetIO().DisplaySize;
    float fit=std::max(screen.x/1920,screen.y/1080);
    ImVec2 size{1920*fit,1080*fit};
    ID3D11ShaderResourceView* texture=frostedBackground.Get();
    bool backdrop=live && prepare(overlay);
    if(backdrop) {
        size=screen;
        texture=overlay.view.Get();
        overlay.args={5.f/size.x,5.f/size.y,3.45f,2};
        list->AddCallback(take,&overlay);
        list->AddCallback(bindFX,&overlay);
    }
    auto uv=[&](ImVec2 p) {
        return ImVec2{.5f+(p.x-.5f*screen.x)/size.x,.5f+(p.y-.5f*screen.y)/size.y};
    };
    list->AddImageRounded((ImTextureID)texture,a,b,uv(a),uv(b),filter,radius);
    if(backdrop) list->AddCallback(bindTextShader,nullptr);
}
void blur(ImDrawList* list,float a) {
    if (!prepare(frosted)) return;
    frosted.args={a*2.9f/frosted.width,a*2.9f/frosted.height,a*2.6f,a};
    list->AddCallback(take,&frosted);
    composite(list,frosted);
}
void captureTheme(ImDrawList* list) {
    if (prepare(previous)) list->AddCallback(take,&previous);
}
void reveal(ImDrawList* list,ImVec2 p,float r) {
    auto size=ImGui::GetIO().DisplaySize;
    if (!previous.view || previous.width!=UINT(size.x) || previous.height!=UINT(size.y)) return;
    previous.args={p.x,p.y,r,-1};
    composite(list,previous);
}
} // namespace aster::gfx
namespace aster {
bool initialize(ID3D11Device* device) {
    gfx::gpu=device;
    return gfx::createTextShader(device) && gfx::fonts() && gfx::loadBackground(device) && gfx::initFX();
}
void shutdown() {
    using namespace gfx;
    frosted={}; previous={}; overlay={}; frostedBackground.Reset();
    textSampler.Reset(); textShader.Reset(); background.Reset();
    fxShader.Reset(); params.Reset(); gpu.Reset();
}
}


