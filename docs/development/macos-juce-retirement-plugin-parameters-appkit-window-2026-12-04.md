# 汎用プラグインパラメーターのAppKit独立窓

汎用窓の本文・スライダー・チェック・ラジオ・候補一覧・グループの開閉をAppKitへ直接接続した。Reskiaがボタン、値、グループの罫線と共用スクロールバーを描く。音声側はheadlessのAudioProcessorを使い、変更通知、正規化、プラグインの状態保存を既存の処理へ渡す。汎用窓を閉じるとパラメーターの監視を解除し、割当窓のOpen Editorへ戻る。[AppKit窓](../../apps/desktop/src/appearance/NativePluginParameterWindow_mac.mm) · [音声側のアダプター](../../apps/desktop/src/appearance/PluginParameterEditor.cpp)

署名済みarm64展開候補のSHA-256は `7d9fae1f6a62e2f00be1d7d46b0312b1816b535f9035683f219110937fae6b26`、ZIPは `31595c8b6b532a3dbbd770fd962d8683609144a6b85e721a0c8c14bde1e3fe67`。標準160件と比較159件のCTestが通過した。標準の `Viewport` 直接生成は16から15翻訳単位へ減り、描画専用66オブジェクトにJUCEヘッダー参照は0件だった。標準リンクの `juce_graphics` 18入力と `juce_gui_basics` 5入力を引き継ぐ。[署名候補と監査](../../local/juce-retirement-dec01/appkit-plugin-parameters-window-signed.dGrwJH/)

英語2×のParameter Probeは0.65→0.50、日本語1×のRouting ProbeはBypassをOn→Offに変更した。フォーカス復帰、別起動の保存値と48 kHz再演奏を照合し、範囲WAVは先行とそれぞれ全バイト一致した。英語では倍率往復で前フレームの保持と復旧、日本語では初回失敗と復旧を確認した。英語の初期スライダー13,440画素は先行と一致し、本文214,000画素のうち1,476画素に差があり最大RGB差は5だった。[日英試験と画素](../../local/juce-retirement-dec01/appkit-plugin-parameters-window-proof.IQEDki/)

離散値の一覧でFull／Half／Silent、Escの取消し、Halfの保存と別起動を確認した。数値のProbe Stepsはスライダーで編集できる。48 kHzのWAVで対象音源の24,000フレームは1/2の音量となり、整数化による差は最大1だった。他の音源の48,000フレームは一致した。割当窓でPChannel 1の行を選んだまま7を入力して割り当て、一覧更新後も7を保持することを確認した。11行の保存・別起動で発音し、停止後ピークと外部callback欠落・期限超過は0だった。[離散値の状態とPCM](../../local/juce-retirement-dec01/final-native-enum-en2/) · [PChannelの再試験](../../local/juce-retirement-dec01/appkit-plugin-parameters-window-proof.IQEDki/native-scan-retain-en2/)

リサイズ角の外へスクロール矢印を移した後続候補 `f49e63cc…` で合成VST3の長いグループを照合した。開閉でスクロールバーが消失・再表示し、ホイールで位置60、矢印長押しで236へ移動した。最下行のスライダーを矢印キーで0.50→0.51に変更し、位置0へ戻った。試験用プラグインはユーザー用フォルダから回収した。追加素材の作成時に再リンクした先行VST3は、保存コピーから元のSHA-256と署名を復元し、中間アーカイブは元の35メンバーの順序を照合して復元した。[長いグループ](../../local/juce-retirement-dec01/appkit-plugin-parameters-window-proof.IQEDki/vertical-scroll-final-en2/) · [合成素材の来歴](../../local/juce-retirement-dec01/appkit-plugin-parameters-window-proof.IQEDki/scroll-fixture/)

候補、日英のGUI・別起動・PCMとスクロールの検証資料をCT2000X8へ保管し、全ファイルのSHA-256と展開後の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-plugin-parameters-help-reading-2026-12-04.tsv)
