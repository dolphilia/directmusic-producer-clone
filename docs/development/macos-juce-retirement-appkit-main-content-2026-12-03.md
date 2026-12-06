# メイン窓の文書ホスト

標準のメイン窓からJUCEの `DocumentWindow` を外した。AppKitが窓を所有し、既存のメインコンテンツを最小限の `TopLevelWindow` 入力peerに置く。表示範囲と全画面の復元にはAppKitの窓位置を使う。既存の移動、ショートカット、終了確認のコマンドへ接続する。初回候補では `TopLevelWindow` の階層変更通知からpeerが作り直されたため、AppKitが所有する窓ではその再作成を止めた。標準のメイン窓は起動時からAppKitを使い、比較構成は従来の窓を起動できる。[メインコンテンツと入力peer](../../apps/desktop/src/Main.cpp) · [AppKitの窓](../../apps/desktop/src/appearance/AppKitWindow_mac.mm)

先行は `e429df4b…`、展開した署名済み候補は `ff5daa691ae403075669354921ad463d7b2b08459468a548cae96ac6022ed9c7`、ZIPは `ad28269cbc03979dcba8dcd61789b1906ebcd48762f342da13c27c5ab8a95f40`。標準160件と比較159件のCTestが通過した。候補253ファイルと証拠243ファイルを保管先と照合した。[保管台帳](../../local/external-storage/juce-retirement-appkit-main-content-2026-12-03.tsv)

- `Windows Focus Baseline.pro` の英語2×で移動、リサイズ、全画面と通常表示、最小化と復元、通常の別起動、全画面での別起動と通常表示への復帰を先行と比較した。9状態のフレーム座標が一致した。日本語1×でも同じウィンドウ操作と別起動、およびOpenパネルの取消しを確認した。日本語の実行では `PRODUCER_APPKIT_WINDOWS=0` を指定し、標準のメイン窓がAppKitで開くことを確認してから、ディスプレイを2×に戻した。
- `Meter Study.pro` を直接起動とLaunchServicesから開いた。通常診断PNGのSHA-256は先行と同じ `6642eac2c1a34232556e0b91b46490c0548b5902a4fb2c48bd974c6f61856bf6` だった。F1でHelpを開き、Command＋Wで閉じて文書に復帰した。英語のSettings、参照Projectパネル、変更した文書の終了取消しと破棄を照合した。
- 同じ展開候補の48 kHz Core Audio callbackで初回10,892、合計33,048の発音フレームを観測し、2回の停止ピークは0だった。署名候補では初回試作に出たAppKitの埋め込み警告が消えた。入力peerと標準の `juce_gui_basics` は段階6の残件である。
