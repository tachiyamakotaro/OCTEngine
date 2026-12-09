/*!
 * @brief 反射鏡の縁取り（MirrorOutlineRenderer）
 *
 * 鏡と同じモデルを少し大きくして置き、裏側の面（表側の面は C++ で消している）を1色で塗るだけ。
 * 手前の鏡に隠れない、まわりの細い所だけが見えるので、それが縁取りになる。
 * 半透明で描くので、返す a は「濃さ」（mainRT の α = カメラからの距離は、Material.cpp の設定で書き換わらない）。
 *
 * model.fx を include して、頂点シェーダーはそのまま使う（ライトの計算はしない）。
 * 線の色は、model.fx の DirectionLightCb（b1）の最後に足す（MODEL_CB_EXTRA）。
 * C++ 側は MirrorOutlineRenderer::Constants（ライトの値の後ろに色をつなげた構造体）。
 *
 * エントリーポイント
 *   PSMainMirrorOutline
 */

// model.fx の DirectionLightCb の最後に足す値（C++ の MirrorOutlineRenderer::Constants と同じ並び）
//   mirrorOutlineColor : rgb = 線の色（明るさをかけたもの）, a = 濃さ
#define MODEL_CB_EXTRA float4 mirrorOutlineColor;

#include "model.fx"


float4 PSMainMirrorOutline(SPSIn In) : SV_Target0
{
    return mirrorOutlineColor;
}
