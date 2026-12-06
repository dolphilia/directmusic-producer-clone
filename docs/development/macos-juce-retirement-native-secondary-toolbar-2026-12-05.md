# Secondary Segment ToolbarのAppKit操作と浮動窓

2026-12-05。段階6b。枠数の編集とスピン、各枠の割当・再生・試聴設定をAppKitへ移した。Reskiaで枠数と行を描き、ドックでは横、浮動窓では縦のスクロールバーを配置する。可変サイズの浮動窓から埋め込みpeerを外した。標準Releaseの全ツールバーが、ドック時の操作部と浮動時の本文・枠をAppKitで提示する。[ツールバー](../../apps/desktop/src/appearance/NativeSecondaryToolbar_mac.mm) · [設定と再生への接続](../../apps/desktop/src/appearance/SecondaryToolbar.cpp)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `e05131e673a4276dea51b119a582d19efca369aa017c549652aedce67f0d7420` |
| 署名済みZIP | `f1d237223a286301f4822447dfb01afb0f62c80fc687e32caa492b35805b4548` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |

英語2×の浮動と日本語1×のドックで、スピン、枠数の入力、Esc、Return、Tab、別起動の7枠を確認した。試聴設定ではAlign to BeatとAfter Prepare Timeを確定し、取消しから元の値へ復帰した。日本語で試聴設定の初回描画失敗から復旧した。英語の浮動窓は、埋め込みpeerの診断が `false` で、先行と同じ291×175→369×231 ptのリサイズ、タイトルドラッグとEsc、主窓への追従、別起動での位置復元を確認した。縦横とも17番枠までスクロールし、矢印の長押し、17番枠の設定、先頭への復帰を照合した。[枠数と浮動窓](../../local/juce-retirement-dec01/appkit-native-secondary-toolbar-proof.WKz41w/fixed-slots-float-en2/) · [日本語と初回復旧](../../local/juce-retirement-dec01/appkit-native-secondary-toolbar-proof.WKz41w/fixed-slots-dock-ja1/) · [リサイズと移動](../../local/juce-retirement-dec01/appkit-native-secondary-toolbar-proof.WKz41w/fixed-resize-en2/) · [縦スクロール](../../local/juce-retirement-dec01/appkit-native-secondary-toolbar-proof.WKz41w/fixed-scroll-float-en2/) · [横スクロール](../../local/juce-retirement-dec01/appkit-native-secondary-toolbar-proof.WKz41w/fixed-scroll-dock-en2/)

欠落参照を持つ `Secondary Slots.pro` で、割当一覧のEsc、Cue Bへの割当、コンテキストメニューの取消しと解除、キーボードでの割当と解除を操作した。Bookmarkの更新後に保存したProjectは先行の保存と全バイト一致し、SHA-256は `188bc3b03b5f10b26f136ca23384a61b274b0977f778d3f4af53c53c21eb0e35` だった。[浮動窓の割当と保存](../../local/juce-retirement-dec01/appkit-native-secondary-toolbar-proof.WKz41w/accepted-assign-float-en2/)

48 kHzのCore Audioで待機を取り消し、Cue AとChime Motifを同時再生してCue Aだけを停止した。全停止後はピーク0で、外部コールバックの欠落と描画期限超過は0件だった。ドックから浮動化と再ドックを行い、別プロセスで5枠を復元した。Cue Aの範囲WAVは48 kHz・ステレオ・16 bitの960,000フレームで、先行の出力と全バイト一致した。音響録音・聴取は統合試験に引き継ぐ。[再生と再ドック](../../local/juce-retirement-dec01/appkit-native-secondary-toolbar-proof.WKz41w/cues-reskia/) · [範囲WAVと数値](../../local/juce-retirement-dec01/appkit-native-secondary-toolbar-proof.WKz41w/secondary-audio.json)

標準ReleaseのCTest全160件と比較構成全159件が通過した。展開アプリの署名と監査用再リンクの `__TEXT,__text` を照合した。描画専用88オブジェクトのJUCEヘッダー参照は0件で、標準リンクには `juce_graphics` 18オブジェクトと `juce_gui_basics` 5オブジェクトが残る。候補265件と証拠518件をCT2000X8に保管し、ハッシュと展開アプリの署名を照合した。[候補とリンク監査](../../local/juce-retirement-dec01/appkit-native-secondary-toolbar-fixed-signed.jiSnEd/) · [外部保管台帳](../../local/external-storage/juce-retirement-native-secondary-toolbar-2026-12-05.tsv)
