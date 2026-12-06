# Secondary Segment Audition OptionsのAppKit独立窓

標準Releaseでは各Secondary枠の番号からAppKitのモーダルを開く。Reskiaで枠、説明、境界、ラジオ、チェックとボタンを描く。境界の選択、フォーカスとAXはAppKitが扱う。確定時だけ元の枠へ設定を反映し、Bookmarkと演奏の予約処理に既存の値を渡す。Reskiaなしの比較構成で従来のフォームを使う。[ツールバーの入口](../../apps/desktop/src/appearance/SecondaryToolbar.cpp:660) · [独立窓](../../apps/desktop/src/appearance/SecondaryAuditionWindow_mac.mm)

署名済み展開候補の実行ファイルSHA-256は `2274c509c68d6b9d794e5b9eb5c44601d545c731a73dcfa52a57590c2b62500b`、ZIPは `fc4f848f704b0f978153eb420fd53392eafc1141fc0c6077197cf14bf6e8b115`。アーム64で署名を照合し、標準ReleaseのCTest 160件と比較構成159件が成功した。再リンクの実行コードは署名済み候補と一致した。`AuditionDialog` は比較オブジェクトだけにあり、標準で `DesktopWindow` を直接参照するソース単位は11から10になった。独立窓のオブジェクトにJUCEヘッダーとシンボル参照は0件。描画用54オブジェクトのJUCEヘッダーは0件で、製品には `juce_graphics` 18、`juce_gui_basics` 5オブジェクトを引き継ぐ。[候補とリンク監査](../../local/juce-retirement-dec01/appkit-secondary-audition-signed.kiKMqA/)

`Windows Focus Baseline.pro` で枠数のスピン、Esc・Return・Tabと7枠の別起動復元を確認した。英語2×のドックと日本語900 pt・1×の浮動ツールバーから試聴設定を開き、10件の境界一覧でキーを使ってAlign to Beatを選んだ。この境界ではStart at next markerが無効になり、開始位置のラジオが有効になった。Escで元の境界に戻し、After Prepare Timeを確定して再表示した。英語2×の窓は `(462,297)`、446×244 ptで先行 `393945ba…` と一致した。比較した435,296画素のうち初期14,961、整列16,028、確定後16,073画素に差があり、最大チャンネル差は各10だった。[日英の操作と画素](../../local/juce-retirement-dec01/appkit-secondary-audition-proof.uBdsntlX/)

日本語1×の背景初回失敗と、英語で同じEV2785を2×→1×→2×と変更した際の背景失敗から復旧し、設定の確定、再表示と別起動を確認した。親フォームの診断PNGは1×で446×216、2×で892×432 pxだった。[初回復旧と診断](../../local/juce-retirement-dec01/appkit-secondary-audition-proof.uBdsntlX/signed-accept-ja1/) · [倍率往復](../../local/juce-retirement-dec01/appkit-secondary-audition-proof.uBdsntlX/signed-resize-en2/)

`Secondary Slots.pro` でBookmarkからCue AとChimeを呼び出し、Quick Responseを取り消した後、After Prepare Timeを確定した。Host演奏中のCue Aの待機を取り消すとWaveは0フレームのままだった。再予約するとCue AのWaveとChimeのDLSが重なり、Cue Aだけを止めてもChimeが続いた。全停止後のピークは0、48 kHzの確認区間は1,649 callbackで、Waveは48,000フレーム、DLSは122,880フレーム、外部callback欠落と期限超過は0件。ツールバーを浮動化して両割当を保持し、再ドック後に設定した5枠を別起動で復元した。[48 kHzの状態と波形](../../local/juce-retirement-dec01/appkit-secondary-audition-proof.uBdsntlX/cues-reskia/)

別プロセスのExport AudioからCue Aの0〜30,720 tickを書き出した。48 kHz・16-bitのステレオPCMは960,000フレーム、ピーク3,878で、先行WAVと全バイト一致した。SHA-256は `ffcec9b994066538215185843d2c50180e42819ffa27659ac55bd2a7c9a844da`。[範囲WAVと比較結果](../../local/juce-retirement-dec01/appkit-secondary-audition-proof.uBdsntlX/wave-export-confirm/)

候補264ファイルと検証資料442ファイルをCT2000X8へ保管し、全ファイルのSHA-256と展開後の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-secondary-audition-appkit-window-2026-12-04.tsv)
