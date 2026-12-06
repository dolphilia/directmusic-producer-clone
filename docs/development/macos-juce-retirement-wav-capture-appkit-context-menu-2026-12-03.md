# WAV収録メニューのAppKit所有

WAV収録ツールバーの音源選択と収録中の取消しをAppKitのウィンドウ・入力・AXに移した。音源の見出しは選択対象から外し、チェックと設定は既存の収録状態に対応する。[ツールバー入口](../../apps/desktop/src/Main.cpp) · [AppKitのメニュー](../../apps/desktop/src/appearance/ClassicChoicePopup_mac.mm)

署名済みarm64展開実行ファイルのSHA-256は `24888b3eea854e29d2502bad6c5ed9dcf7d8b329cdfaa5ce2523a029df366a20`。ZIPは `212c767c3ca66b8ccbced3ba0e37c36ce8fecbbeba3aadf0238a9ac481d07dc6`。標準160件と比較159件のCTest、保管先の署名、パッケージ253件・実行資料55件を照合した。[保管台帳](../../local/external-storage/juce-retirement-wav-capture-appkit-context-menu-2026-12-03.tsv)

`Path Designer Proof.pro` で日英のAutomaticからMix Outputへ切り替えた。英語2×はマウス、日本語1×は下キー・Returnを使った。25 ptの無効な見出し、17 ptの3項目、日英のチェックと日本語での初回失敗からの復旧を確認した。英語2×の専用PNGのSHA-256は `dbb4c86d76336a0f6b573bcdaa1fb35c6a147f70987f0bb3dbed99ac8dccc754` で旧ホストと全バイト一致した。[英語](../../local/juce-retirement-dec01/appkit-wav-capture-owner-proof.3hJe7h/capture-en2/) · [日本語](../../local/juce-retirement-dec01/appkit-wav-capture-owner-proof.3hJe7h/capture-ja1/)

48 kHzのCore Audioで収録を英語81,920フレーム、日本語78,848フレームまで計測した。DLSの信号があり、ルーティング・外部callback・収録の欠落と期限超過は各0。メニューから取り消すと出力先にWAVが残らず、Project一式も入力と一致した。
