# Tempo、Time SignatureとVar Switch PointをAppKitに直接配置

TempoとTime Signatureの数値欄、スピン、拍子の記号と変更ボタンをAppKitに直接載せた。既存の拍子シートを浮動Propertiesの子として開き、確定・取消し後は変更ボタンに戻る。Var Switch Pointも直接載せ、4つの条件欄、32のVariation、混合状態と複数選択の編集を従来の履歴へ接続した。Var Switch Pointの状態計算と編集処理は比較構成と共有する。[TempoとTime Signature](../../apps/desktop/src/editors/NativeTimingProperties_mac.mm) · [Var Switch Point](../../apps/desktop/src/editors/NativeSwitchPointProperties_mac.mm)

署名・展開したarm64実行ファイルのSHA-256は `5ce514085adef03938ce080c8f827082cf7a94dcee00fac1fb626db04ffb3035`、ZIPは `762dd489efb3872146b2cb373cf5e695c1b349d40b945a1064582a75eb3b5882`。標準160件と比較159件のCTestが通過した。CT2000X8上で候補265ファイル、Tempo・Time Signatureの資料1,164ファイルとVar Switch Pointの資料652ファイルのハッシュ、展開アプリの署名を照合した。標準の描画専用123オブジェクトのJUCEヘッダー依存は0件。製品全体には `juce_graphics` が18入力、`juce_gui_basics` が5入力残る。[保管台帳](../../local/external-storage/juce-retirement-native-timing-and-switch-2026-12-05.tsv) · [リンク監査](../../local/juce-retirement-dec01/appkit-native-timing-switch-focus-signed.R4UHBQ/linkage/)

## TempoとTime Signature

- `Tempo Study.pro` の `Tempo Boundary.sgp` で、Tempoの96.50 BPMをEscで維持し、Tabで111.75 BPMを確定した。Time Signatureは6/8・3分割の表示、シートでの取消しと6→5拍の確定・Undo、親のフォーカス復帰、空小節での無効、Measure 4→3を確認した。両フォームで日英と履歴・別起動、診断、初回と倍率変更の失敗後の復旧を照合した。[操作と診断](../../local/juce-retirement-dec01/appkit-native-timing-properties-proof.NA9h5Q/)
- 英語2×ではTempoの選択中の入力を含む189,344画素と、Time Signatureの173,824画素が先行 `9c8a6ce8…` と全画素一致した。数値入力のAX矩形は各辺1 pt内側にあり、ラベルとボタンの矩形は一致した。Tempoの保存SGPは `6c06c04103c37abc273cb750dfda709a8fcc0af63a944c2f14e23598fb17bd0f`、Time Signatureは `856a6b8b817349b0833c08b66cfa2fb07746fdf9c03f9c3e56cebd9df131eaf1` で先行と一致した。独立検査では `tetr` の4,608 tickのBPMと、`tims` の9,216→6,144 tickおよび `segh` の長さを確認した。[画素比較](../../local/juce-retirement-dec01/appkit-native-timing-properties-proof.NA9h5Q/accepted-pixels.txt) · [独立RIFF検査](../../local/juce-retirement-dec01/appkit-native-timing-properties-proof.NA9h5Q/accepted-riff.json)
- 0〜11,520 tickの範囲WAVは、Tempoが360,692フレーム、Time Signatureが362,283フレームで先行と全バイト一致した。新しいプロセスの48 kHz Core Audioで、初回の非ゼロフレームをそれぞれ16,012と16,524記録し、再演奏と両Stop後のピーク0を確認した。[範囲WAVとCore Audio](../../local/juce-retirement-dec01/appkit-native-timing-properties-proof.NA9h5Q/timing-audio-accepted/)

## Var Switch Point

- `FarmGameProject.pro` の `SSBird.sgp` でPChannel 13の複数選択を使った。Enter側Chord ChangeとVariation 2は混合時119、全件オン時0、未選択のVariation 3は255を記録した。英語2×でTabとSpaceによる確定、日英でマウスと履歴、診断、別起動、初回と倍率変更の失敗後の復旧を確認した。英語2×の通常表示239,568画素とAXの表示・矩形が先行 `05bebfc1…` と一致した。先行の移行候補 `49924c39…` の日本語試行では2回目のUndoが反映されず、同候補の再試行と受入候補で通過した。[画素と操作](../../local/juce-retirement-dec01/appkit-native-switch-point-proof.E7wzHR/) · [混合状態](../../local/juce-retirement-dec01/appkit-native-switch-point-proof.E7wzHR/mixed-check-accepted-pixels.json)
- 位置12のChord Changeと位置16のVariationマスクを独立検査した。保存SGPは `07918358c14ed0816488aeb5bba95be0b245265c88958166bf1c48018c3b68c4`。0〜4,608 tickの48 kHz範囲WAVは先行と全バイト一致し、172,800フレーム、SHA-256は `aa618fa8ad702a320572e5f85725cf30ebf872f8b8a03a1fa4ab08605ca7b8d5`。別起動でCore AudioのDLS 8,128フレームを確認し、停止後のピークと処理期限超過・外部コールバック欠落・ルーティング欠落は0だった。[保存と別起動](../../local/juce-retirement-dec01/appkit-native-switch-point-proof.E7wzHR/switch-accepted-en2/) · [範囲WAV](../../local/juce-retirement-dec01/appkit-native-switch-point-proof.E7wzHR/audio-proof-accepted/)

音響録音・聴取と物理ディスプレイ間の移動は統合試験へ引き継ぐ。
