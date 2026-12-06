# WAV収録ツールバーの音源メニュー

WAV収録ツールバーの音源選択と収録中の取消しを共用Reskia面へ移した。音源一覧のタイトルを同じ面が描き、選択できない見出しとしてAXにも提示する。選択と録音の制御は既存のコマンドが扱う。[ツールバーの入口](../../apps/desktop/src/Main.cpp) · [メニュー面](../../apps/desktop/src/appearance/NativePopupMenuLook.h)

署名済みarm64展開実行ファイルのSHA-256は `09a0686b21e01af7f1c95171718cc2a2a5aa10d4677ded3360f058c18789bc4c`。ZIPは `5453d833acd26359405d0cb905fbbf86566a360ae976b806476e54a9d344c69a`。標準160件と比較構成159件のCTestが通過し、保管先の署名とパッケージ253件・実行資料89件を照合した。[保管台帳](../../local/external-storage/juce-retirement-wav-capture-menu-2026-12-03.tsv)

`Path Designer Proof.pro` を開き、収録先を選んで右クリックした。Automaticにチェックが付き、Esc後に開き直してMix Outputを選ぶとチェックが移った。英語2×で見出しと3項目を表示した専用PNG、日本語1×でメニュー面の初回失敗と復旧を確認した。見出しは先行表示と同じ `WAV Capture Source`。[英語の専用PNG](../../local/juce-retirement-dec01/appkit-wav-capture-menu-proof.n9kG72/wav-menu-en2-verified/diagnostic.png) · [日本語のメニューAX](../../local/juce-retirement-dec01/appkit-wav-capture-menu-proof.n9kG72/wav-menu-ja1-localized/source.all-ax)

Mix Outputで `Send Arrangement.sgp` を再生し、48 kHzのCore Audioで収録中のフレームを英語83,968、日本語77,824まで確認した。DLSの発音があり、ルーティング・外部callback・収録の欠落、レンダー期限超過は各0だった。収録中の右クリックからCancel WAV Captureを選び、`WAV capture cancelled` と出力先にWAVが残らないことを確認した。両試行のProjectは全ファイルが操作前後で一致した。AudioPath FileOutputはメニューの表示までを照合した。[英語](../../local/juce-retirement-dec01/appkit-wav-capture-menu-proof.n9kG72/wav-menu-en2-verified/) · [日本語](../../local/juce-retirement-dec01/appkit-wav-capture-menu-proof.n9kG72/wav-menu-ja1-localized/)
