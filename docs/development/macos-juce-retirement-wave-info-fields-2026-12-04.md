# Wave Infoの入力部品

DLSプール内と独立WaveのInfoで、隠して使っていた7つの `ProducerInsetTextEditor` を標準から外した。Subject・Author・Copyright・Informationの位置を既存のAppKit入力とフォーカスに直接渡す。Sample Rate・Sample Size・LengthはPCM情報を読み取り専用欄へ渡す。標準のフォームのコンストラクターに旧部品の生成参照は0件、比較構成には7件だった。[フォームと値の接続](../../apps/desktop/src/editors/ProducerProperties.cpp) · [機械語とリンク監査](../../local/juce-retirement-dec01/appkit-wave-info-fields-signed.yEhAi5/linkage/)

署名済み展開候補のarm64実行ファイルは `6194f6429640f988e6edac8e65dc383bd094fd7174a13655df64ce4915ca653a`、ZIPは `0601a4137b319490d2aa945ce45b4dff7c1a7dbe65fe4b1b0efaa32c6fcc0efd`。標準Releaseの160件と比較構成159件のCTestが通過した。共用のProperties本文は埋め込みpeerを使う。[候補とCTest](../../local/juce-retirement-dec01/appkit-wave-info-fields-signed.yEhAi5/)

日本語のDLSプール内 `Mac Tone` と英語の独立Wave `Stereo` で、SubjectのReturn、Authorのフォーカス移動による確定、Copyrightと複数行InformationのEscと確定を照合した。TabでSubjectからCopyrightへ進み、Shift+Tabで戻った。Sample Rateの48,000は入力を試しても変わらず、プールではEdit GUIDの取消しからInfoに戻った。両方でWaveタブへの切替、Undo／Redo、保存と別起動を確認した。[プール内Waveの操作](../../local/juce-retirement-dec01/appkit-wave-info-fields-proof.k1kxqP/candidate-pool-dls-direct/) · [独立Waveの操作](../../local/juce-retirement-dec01/appkit-wave-info-fields-proof.k1kxqP/candidate-standalone-dls-direct/)

両条件で2×→1×→2×を照合した。プール内は最初の描画失敗後に入力・保存し、782×408 pxの診断PNGを採取した。独立Waveの診断PNGは834×468 px。2×のInfoパネルでは、先行候補からプール内3,536／362,848画素、独立Wave4,196／437,016画素が変わり、最大チャンネル差は5と6だった。[倍率・診断と画素比較](../../local/juce-retirement-dec01/appkit-wave-info-fields-proof.k1kxqP/info-frame-comparison.txt)

保存DLPとWVPは先行候補 `6af5120f…` による同じ操作の結果と全バイト一致した。SHA-256はDLPが `bd558866489664cf1308736033ac2eb31a8b23c50c427b753ca639cfd3cfc2a8`、WVPが `b1deb4070647e154978a37d3d5bc6cc82b5962f3994a72aa44838974b8f6c830`。独立RIFF検査で4項目の値を読み取り、`fmt `・`wsmp`・`data` が編集前と全バイト一致することを確認した。[保存値と音声データの独立照合](../../local/juce-retirement-dec01/appkit-wave-info-fields-proof.k1kxqP/wave-riff-verification.json)

候補266件と検証資料394件をCT2000X8へ保管し、全件のハッシュと展開バンドルの署名を確認した。[保管台帳](../../local/external-storage/juce-retirement-wave-info-fields-2026-12-04.tsv)
