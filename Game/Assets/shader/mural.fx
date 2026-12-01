/*!
 * @brief 壁画（崩れ落ちずに残った遺跡の壁と、そこに白い線で描かれた操作の絵）
 *
 * 地形と同じ箱（Box.tkm。テクスチャは地形と同じ rock.DDS）を置き、
 *   ・石の模様は stage.fx と同じく「ワールド座標」から UV を作って貼る（地形の石と大きさ・並びがそろう）
 *   ・壁画の画像（t11）で、壁の形（崩れた上の端）・白い線・暗い所を決める
 * 画像のチャンネル（Tools/gen_mural_textures.py）
 *   A … 壁があるか（0.5 より小さい所は描かない = 崩れてなくなった所）
 *   R … 白い線の濃さ
 *   G … 暗さ（崩れた端のまわり・ひび）
 * 手前の面（カメラに向いた面）だけ描く（真正面から見るので、板1枚に見える）。
 *
 * model.fx を include して、頂点シェーダーとライトの計算はそのまま使う。
 * 値は model.fx の DirectionLightCb（b1）の最後に足す（MODEL_CB_EXTRA）。
 * C++ 側は MuralRenderer::MuralValues（ライトの値の後ろにつなげた構造体）。
 *
 * エントリーポイント
 *   PSMainMural
 */

// model.fx の DirectionLightCb の最後に足す値（C++ の MuralRenderer::MuralValues と同じ並び）
//   muralRect  : xy = 壁の左下, zw = 壁の右上（ワールド）
//   muralStone : x = 石のテクスチャ1枚ぶんのワールドの長さ, y = 壁の明るさ, z = 暗い所（G）の暗さ
//   muralChalk : rgb = 線の色, a = 線の濃さ
//   muralGlow  : x = 線が自分で光る強さ
// （fxc は複数行のマクロの中のコメントをうまく読めないことがあるので、マクロは1行で書く）
#define MODEL_CB_EXTRA float4 muralRect; float4 muralStone; float4 muralChalk; float4 muralGlow;

#include "model.fx"

// 壁画の画像（MuralRenderer が拡張 SRV の 1 番 = t11 につなぐ）
Texture2D<float4> g_muralTexture : register(t11);

// 画像の端（壁の外側）を読まないように、UV をこの分だけ内側に寄せる
static const float MURAL_UV_EDGE = 0.001f;
// これより A が小さい所は描かない（崩れてなくなった所）
static const float MURAL_WALL_CLIP = 0.5f;
// テクスチャ1枚ぶんの長さが 0 や負のときに割り算で壊れないようにする下限（stage.fx と同じ）
static const float MURAL_MIN_STONE_SIZE = 1.0f;


float4 PSMainMural(SPSIn In) : SV_Target0
{
    // 手前の面（法線が -Z = カメラのほう）だけ描く
    clip(-normalize(In.normal).z - 0.5f);

    // ワールドの位置 → 壁の中の位置（0〜1）。画像は上が V = 0 なので、上下を反転する
    float2 size = max(muralRect.zw - muralRect.xy, float2(1.0f, 1.0f));
    float2 pictureUV = (In.worldPos.xy - muralRect.xy) / size;
    pictureUV.y = 1.0f - pictureUV.y;
    pictureUV = clamp(pictureUV, MURAL_UV_EDGE, 1.0f - MURAL_UV_EDGE);
    float4 picture = g_muralTexture.Sample(Sampler, pictureUV);
    clip(picture.a - MURAL_WALL_CLIP);

    // 石の模様：地形（stage.fx の手前の面）と同じ UV
    In.uv = float2(In.worldPos.x, -In.worldPos.y) / max(muralStone.x, MURAL_MIN_STONE_SIZE);
    float4 lit = CalcLitColor(In, true);

    // 壁：地形より少し暗くして「奥の壁」に見せる。崩れた端とひびはさらに暗く
    float3 wall = lit.rgb * muralStone.y * (1.0f - picture.g * muralStone.z);

    // 白い線：石の色ではなく線の色にライトを当てる（ライト = 石の色で割った明るさ）。少しだけ自分で光る
    float3 stoneAlbedo = albedoTexture.Sample(Sampler, In.uv).rgb;
    float3 light = lit.rgb / max(stoneAlbedo, float3(0.05f, 0.05f, 0.05f));
    float3 chalk = muralChalk.rgb * (light + muralGlow.x);

    float3 color = lerp(wall, chalk, saturate(picture.r * muralChalk.a));

    // a は model.fx と同じく「カメラからの距離」のまま返す
    return float4(color, lit.a);
}
