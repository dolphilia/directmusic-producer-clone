# 0007 macOS C++版のReskiaとAppKitの配布判断

2026-11-29。arm64の展開候補で、計画対象の描画をReskia、ウィンドウ管理をAppKitへ既定切替できると判定した。候補の実行ファイルSHA-256は `a932fa9b73fbd87d9c95132de5cd0bd917a824b696bce22aeaa8af1aa61534f2`。[移行計画](../plans/macos-reskia-rendering-migration-plan.md) · [展開候補の統合検証](../development/macos-reskia-integrated-2026-11-29.md)

同じ候補で比較した画面は、Windowsクラシック外観の配置、操作領域、選択や押下の表示を保持する。試験した編集、保存値と別起動での復元は両方式で一致した。残った表示差は主に文字、点模様、アンチエイリアスにある。AppKit窓に重なった影は修正し、子窓の移動、整列、全画面と最小化からの復元を再確認した。通常構成とReskia構成のCTestは各159件成功した。オフラインWAVは18本すべて移行前と一致し、実機のCore Audioで再生と停止を確認した。

試作候補の切替設定は、問題調査と再比較に使う。今回の判定は固定Reskiaを同梱したarm64候補と、EV2785を1台接続したmacOS実機での受入に基づく。

## 残存描画の移行候補

2026-11-30。残存描画の移行対象を含む候補 `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c` は既定切替を保留する。全対象面について通常表示と最終合成を台帳の状態に対応づけ、横・縦Timelineの入力から画面更新までのp95の差を評価する。倍率の異なる物理ディスプレイ間では、メイン窓・浮動Properties・Helpを移動して再描画と入力を確認する。これらが揃った候補で既定切替を再判定する。[残存描画の完了条件と進捗](../plans/macos-reskia-remaining-rendering-plan.md#比較方法と完了判定) · [再展開候補での試験](../development/macos-reskia-workspace-release-2026-11-30.md)
