# 0005 Rust試作から複数文書の大枠へ進む

2026-11-26（日本時間）。Rustの試作を、複数文書を扱う大枠の検証に進められると判定した。EditPositionのノートを移動して保存したSegmentは、同じ操作をした現行Mac版のReleaseと一致した。Undo／Redo、再生・停止、別起動での復元を確認した。Retina 2倍の900／1280 ptで、GPU／CPUの描画とOSの日本語IMEの候補位置、確定・取消し、選択範囲の置換、保存後の復元も確認した。[実施記録](../development/rust-prototype-cpal-2026-11-26.md)

大枠の最初の試験はJUCE出力で行う。Project Tree、文書領域、Properties、Transportをつなぎ、2文書を切り替えて、前面の文書と編集・再生対象、フォーカス、ショートカット、日本語IMEの対象を現行Mac版と照合する。GPUを標準とし、CPU描画への切り替えを回帰試験に使う。[再構築の進め方](../notes/rust-prototype-and-reconstruction-plan-2026-11-26.md)

## CPALの出力経路

2026-11-26（日本時間）。検証済みのmacOS arm64環境でCPALを選択式の音声出力として組み込めると判定した。48 kHz／256・512 framesで再生・停止・再開、出力先の再選択と集約装置の再接続、WAV・SMF、仮想Core MIDIを照合した。内蔵スピーカーの48 kHz／256 framesでは、ユーザーが両経路の録音を聴き、意図した停止以外に音切れやクリックは聞こえなかったと報告した。[録音・聴取と計測](../development/rust-prototype-cpal-2026-11-26.md#内蔵マイクでの実音比較)

複数文書の初期照合にはJUCE出力を使う。外付け音声機器の物理的な切断・復帰と物理MIDIは、機材を用意できないため今回の判定対象から除外した。[計画書の最終判定](../plans/rust-prototype-cpal-validation-plan.md#7-最終判定) · [対象外の検証](../development/rust-prototype-cpal-2026-11-26.md#今回の判定対象外)
