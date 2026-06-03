#include "FrameWork\main.h"
#include "FrameWork\manager.h"
#include "FrameWork\renderer.h"
#include "FrameWork\texture.h"

 std::unordered_map<std::string, ID3D11ShaderResourceView*> Texture:: m_TexturePool;


ID3D11ShaderResourceView* Texture::Load(const char* FileName)
{
    if (m_TexturePool.count(FileName) > 0)
    {
        return m_TexturePool[FileName];
    }

    wchar_t wFileName[512];
    mbstowcs(wFileName, FileName, strlen(FileName) + 1);

    //テクスチャ
    TexMetadata metadata;
    ScratchImage image;
    ScratchImage mipChain;
    ID3D11ShaderResourceView* texture;
    LoadFromWICFile(wFileName, WIC_FLAGS_NONE, &metadata, image);
    //CreateShaderResourceView(Renderer::GetDevice(), image.GetImages(),
    //    image.GetImageCount(), metadata, &texture);
    GenerateMipMaps(image.GetImages(), image.GetImageCount(), image.GetMetadata(),
        TEX_FILTER_DEFAULT, 0, mipChain);
    CreateShaderResourceView(Renderer::GetDevice(), mipChain.GetImages(),
        mipChain.GetImageCount(), mipChain.GetMetadata(), &texture);
    assert(texture);

    m_TexturePool[FileName] = texture;

    return texture;
}
