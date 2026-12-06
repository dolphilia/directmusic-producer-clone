# AudioPathとScriptのコンテキストメニュー

AudioPath DesignerのMixin／Buffer／Effectセルと、Script Designerの変数・ルーチンから開くメニューを共用Reskia面へ移した。メニューのクリック判定とコマンド実行には既存のホストを使う。[AudioPath](../../apps/desktop/src/editors/AudioPathEditor.cpp) · [Script](../../apps/desktop/src/editors/ScriptEditor.cpp)

アドホック署名済みarm64展開実行ファイルのSHA-256は `475646976d98f9347e7a18386e8a01702594c54278348d84fa8d28a61758fb5f`。ZIPは `7acc846adda056cdaf8f035a30b55c4dfbc175f4bca9fbea8992003431ca9423`。標準160件と比較構成159件のCTestが通過し、保管先で署名とパッケージ253件・実行資料133件のハッシュを照合した。[保管台帳](../../local/external-storage/juce-retirement-audiopath-script-context-menus-2026-12-03.tsv)

- `Path Designer Proof.pro` でEffectsのSend to 4を右クリックし、Insert Send...から専用フォームを開いてEscで閉じた。英語2×では診断PNG、日本語1×ではメニュー面の初回失敗からの復旧を確認した。MixinとBufferは同じメニュー部品を使う。[英語](../../local/juce-retirement-dec01/appkit-audiopath-script-context-menu-proof.o0nyQS/audiopath-en2/) · [日本語](../../local/juce-retirement-dec01/appkit-audiopath-script-context-menu-proof.o0nyQS/audiopath-ja1/)
- `Script Audition Proof.pro` の `Scene Controller.spp` でCount 7の変数メニューからSet Variable...を開き、Escで7を保持した。ルーチンメニューでStartSceneを実行して12へ更新し、両言語の48 kHz Core Audio callbackでDLSの発音を確認した。採取時のピークは両方とも0.0104220463で、ルーティング欠落、外部callback欠落とレンダー期限超過は各0。英語2×の診断PNGと、日本語1×で両メニューの初回失敗からの復旧を照合した。[英語](../../local/juce-retirement-dec01/appkit-audiopath-script-context-menu-proof.o0nyQS/script-en2/) · [日本語](../../local/juce-retirement-dec01/appkit-audiopath-script-context-menu-proof.o0nyQS/script-ja1-localized/)
- 4試行ともProject一式の操作前後のSHA-256は一致した。音声の計測範囲はルーチン実行後から採取時まで。
