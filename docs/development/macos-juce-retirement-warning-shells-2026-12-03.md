# FileOutput・DLS・SignpostのAppKit警告窓

FileOutputとDLS・Signpostの専用警告を、親アプリ窓に所属するAppKitウィンドウへ移した。本文・状態・ボタンは既存のReskia面、モーダルの結果とフォーカスは既存のコマンドへ渡す。[実装](../../apps/desktop/src/Main.cpp) · [専用警告の先行受入](macos-juce-retirement-application-warnings-2026-12-01.md)

先行は `09f9ac57…`。署名展開候補の実行ファイルは `6458086d46768c34aa8bac86fb830b96f7236caa6a7d23ac2f5304a8e87689e4`、ZIPは `c04476af8cbc13fa902ace0320bb3a10b0bb00e44f7f85898cfdc96a473f1d61`。標準160件、比較159件のCTestが通過した。保管先で候補253ファイルと試験資料189ファイルのハッシュ、展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-warning-shells-2026-12-03.tsv)

- DLS Collectionの波形なしで鳴る警告、Compose Chordsの参照不足と和音不一致を通常の入口から表示した。英語2×のクリック・Return、日本語1×のEscで閉じ、TreeまたはCompose Chordsへフォーカスが戻ることを確認した。日本語で初回描画失敗からの復旧、英語DLSで診断PNGを確認した。
- `Path Designer Proof.pro` の既存 `Stems1.wav` と衝突させて、英語2×のOKと日本語1×の長文スクロール・Esc、両方の失敗状態解除と診断PNGを確認した。日本語では初回描画失敗を注入し、同じ起動で復旧した。試験後に2×へ戻した。
- 英語2×の別名再収録では48 kHzのCore Audioで発音し、コールバック欠落0件を確認した。先行と候補の両方で有音のステレオ16-bit・48 kHz WAVを2本ずつ確定した。候補の2本はいずれも117,760フレームで、収録の手動停止時刻が異なる先行の2本は116,736フレームだった。既存 `Stems1.wav` と入力Project一式は試験前後で一致した。
