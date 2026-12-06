# 浮動パレットのAppKit窓と共用ラジオ

標準の浮動ツールバーとProject TreeをAppKit所有の窓へ移した。Reskiaは従来の枠とキャプションに加え、浮動中のツールバーの下地を描く。外枠の寸法、画面座標、親窓への追従、SecondaryのリサイズはAppKitが扱う。共用ラジオの枠、文字、選択とフォーカスもReskiaへ接続した。フォームが選択肢の面をまとめて描く経路では、フォーム側が表示を所有する。[浮動パレット](../../apps/desktop/src/appearance/FloatingStatusWindow.cpp) · [共用ラジオ](../../apps/desktop/src/appearance/ProducerLook.cpp)

先行は `79dfc33d…`。署名展開候補の実行ファイルは `6a1419f2f5592cebda246c960f21c526e364b936d62f079a6ba89cc9c35ca35d`、ZIPは `d743389206f1456817362a4aa632f1dcb5341d49a64eb0ef320747706bc9a6fb`。標準160件と比較159件のCTestが通過した。[保管台帳](../../local/external-storage/juce-retirement-palette-radio-2026-12-03.tsv)

- 英語2×の浮動Secondaryは291×175 ptから369×231 ptへ拡大した。タイトルを動かしてEscで元に戻した。親窓を右36 pt、下24 pt動かすとパレットが追従し、別起動では保存位置の816,464 ptと既定の291×175 ptで開いた。寸法と位置は先行と一致した。途中候補ではクリック時に入力peerがAppKitの親子関係を解除し、パレットが追従しなかった。前面化をAppKitに任せた署名候補で同じ操作を照合した。
- 英語2×でTransportを下部へ再ドックし、浮動Treeを左右キーで開閉した。日本語900 pt・1×のStandardは初回の面作成に失敗した後に復旧し、閉じるボタンでパレットを閉鎖できた。採取した署名候補のログでは、これらの操作に対応する旧ツールバー下地の描画呼出しは0件だった。
- メトロノームのRecord OnlyとAll Playbackを英語2×、日本語1×で試験した。クリック、左右キー、選択とフォーカス、Escapeによる取消し、確定と別起動でのAll Playback復元を照合した。日本語1×で初回の作成失敗後に復旧し、試験後に2×へ戻した。同じ操作で旧 `Classic radio buttons` 描画は先行のみで記録した。
