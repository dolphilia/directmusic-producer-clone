# 横Timelineの行見出し、トラック選択とルーラー

Tempo、TimeSig、Band、Marker、Lyric、Grooves、Chordmap、Signposts、Chord、Style、Segment Trigger、Scriptの見出しと左端のトラック選択を横TimelineのReskia面へ移した。イベントの種類、グループ、Chordの機能・調、Audition Onlyを既存データから取得する。罫線は共通の配置を使い、既存ホストがクリック・ドラッグ・フォーカス・AXを扱う。

## 段階ごとの比較

先行の展開候補は `5c5f2b0e882efc8a52219eaafe483df88319d404fe50b52349c6cb04dea2e920`。見出しの中間候補は `dda6780b7431109f296922f8701964640f90c60aad1204584ef58ffeba400ece`、ZIPは `fe536824c7e465428b48df14a5dec58f7c1c0bcb0c37eecb9ca82fb1671fbbc8`。英語1280 pt・2×でTempo Boundary、Meter Groups、Segment1、Embedded、External、Trigger Scoreを開いた。選択前後の選択欄、仕切りとイベント本体を64行分ずつ比較し、いずれも全画素が一致した。Meter Groupsの見出し幅を36 pt広げて元へ戻し、日本語900 pt・1×では初回サーフェス障害から復旧して拍子行を選択した。いずれの素材でも入力ファイルに変更はなかった。画像の拡大比較で見出し面がSignpostsのCompose Chordsボタンを覆う問題を確認し、最終候補で同じ面へボタンを移した。[見出し比較と日本語の復旧](../../local/juce-retirement-dec01/horizontal-timed-headers-accepted.dda6780b/) · [中間候補の保管台帳](../../local/external-storage/juce-retirement-horizontal-timed-headers-2026-12-03.tsv)

続く中間候補 `1029b8d0c69aea7b96667343b736a410d8a114866bf6ba55e38e1fe325eb60f4` でMuteの見出し・PChannel列・開閉ボタンとParameterの見出しを同じ面へ移した。Muteの開閉ボタンは通常・折りたたみとも先行と全画素一致した。Muteのドラッグ取消し、PChannel 2の拍ミュート解除、Velocityの開始値0.25→0.40、Undo／Redo、保存と別起動を確認した。保存SGPはいずれも先行と全バイト一致した。Muteの0〜11,520 tickとParameterの0〜6,144 tickでは、48 kHzステレオの範囲WAVが編集前後それぞれ先行と全バイト一致した。Velocityの本体の比較範囲も全画素が一致した。標準160件と比較159件のCTestが通過した。[MuteとParameterの操作、画素とWAV](../../local/juce-retirement-dec01/horizontal-mute-parameter-headers-proof.U85Jy8/) · [中間候補の保管台帳](../../local/external-storage/juce-retirement-horizontal-mute-parameter-headers-2026-12-03.tsv)

## ルーラーとCompose Chords

最終候補は `6b8e2c59565ac4c101e4af04902ab7465e2dc31726379bfc113c9720e7141df4`、ZIPは `d06046033d1783c89988ad5f4bb0292009490c6da985f88e2c2d142f26fa8d07`。両構成でCTestが通過した（標準160件、比較159件）。署名を検証し、別の場所への展開後に起動した。保管先と作業先で候補257ファイルと証拠162ファイルを照合した。[候補](../../local/juce-retirement-dec01/horizontal-ruler-compose-signed.OyQ0xC/) · [保管台帳](../../local/external-storage/juce-retirement-horizontal-ruler-compose-2026-12-03.tsv)

英語2×で時計のみ、小節のみ、両方を表示し、最後の1種類がクリックで消えないことを確認した。4画面ともルーラー本体115,200画素とトラック境界7,840画素は先行と全画素が一致した。通常状態のボタンで4階調を超えた差は時計107画素と小節7画素だった。Compose Chordsの通常・押下・取消し後の画像とSeed画面への遷移を照合した。通常状態のボタンは1,444画素のうち56画素で4階調を超える差があり、比較した3状態で各成分の最大差は53だった。取消し後もProjectと文書が全バイト一致した。[ルーラーとCompose Chordsの比較](../../local/juce-retirement-dec01/horizontal-ruler-compose-accepted.6b8e2c59/matrix/) · [展開候補での再試験](../../local/juce-retirement-dec01/horizontal-ruler-compose-accepted.6b8e2c59/signed/)

時計ルーラーを表示した `Segment1.sgp` の再生では、1,622 tickで50,688の非ゼロフレームを48 kHzのCore Audio callbackに記録した。即時停止後は3,277 tickで停止を確認した。音声処理の期限超過と監視・経路の欠落は0件だった。[実機の再生状態と停止](../../local/juce-retirement-dec01/horizontal-ruler-compose-accepted.6b8e2c59/signed/events-candidate-audio/)

横WaveのVariationと開閉、Pattern・Sequenceの残る見出しや背景、位置線の未移行部分と診断PNGを追跡する。
