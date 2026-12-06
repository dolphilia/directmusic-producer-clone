# 参照SegmentのAppKit直接配置とコマンドの記述

2026-12-05、段階6b。読み取り専用の参照Segmentを、独立方式でAppKitの子文書ビューへ直接配置した。既存のTimelineから配置と描画データを受け取り、Reskiaの面・クリップ・操作表示を同じ内容領域へ載せる。AppKitがクリック時のフォーカス、前面への移動とキーボードの転送を受け持つ。共有方式では既存の共用入力に参照文書を載せ、読み取り専用本文を開いたときにも文書ショートカットを受けるようにした。[文書の配置](../../apps/desktop/src/appearance/Workspace.cpp) · [AppKit子文書](../../apps/desktop/src/appearance/AppKitDocumentHost_mac.mm) · [Timelineからの接続](../../apps/desktop/src/editors/Timeline.cpp)

標準版のアプリコマンドは、ラベル、説明、有効・選択・押下表示、既定ショートカットを製品側の記述に保持する。AppKitメニュー、設定の一覧とWave・DLSのPCMボタンへ同じ記述を渡す。編集用peerとのキー交渉では `juce::KeyPress` を使う。[コマンドの記述と実行](../../apps/desktop/src/appearance/NativeApplicationCommands.cpp) · [メニューへの接続](../../apps/desktop/src/appearance/MenuModel.cpp)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `604903e31e026ac008e02b6ef4d435c3129c6e3203c2c96de26e5220b3f07a83` |
| 署名済みZIP | `0cb72c6c437a1c228ca9e316a219782018f55c77603f35c5b2818330cb098611` |
| 監査用再リンクと署名済み実行ファイルの `__TEXT,__text` | `09e7a1bfefe40ca4c1692fd5c3674b94a2f5577e31ed5b75c8fcdfd3c5d3ffa0` |

`Meter Study.pro` を開き、参照Projectの選択を一度取り消した後、`Tempo Study.pro` を追加してTreeから `Tempo Distinct.sgp` を開いた。英語1280 pt・2×の独立と共有、日本語900 pt・1×の独立で、手前の参照文書と背面の編集用 `Meter Boundary` を切り替えた。独立ではControl＋F6で編集用文書に切り替え、英語では参照本文のクリック、日本語ではControl＋Tabで参照文書へ戻った。共有ではControl＋Tabで両方向へ切り替えた。独立の参照文書でpeerが外れ、編集用文書からは従来の入力が使えることを実行状態で確認した。3試行で参照Projectの閉鎖後にメニューから参照名が消え、参照素材全7ファイルのSHA-256が開始時と一致した。[英語・独立](../../local/juce-retirement-dec01/appkit-native-reference-preview-proof.zMqF3N/focus-independent-en2/) · [英語・共有](../../local/juce-retirement-dec01/appkit-native-reference-preview-proof.zMqF3N/focus-shared-en2/) · [日本語・独立](../../local/juce-retirement-dec01/appkit-native-reference-preview-proof.zMqF3N/focus-independent-ja1/)

独立の英語2×では先行 `a06a731c…` と同じ操作で撮影し、ルーラー、Tempo、TimeSig、Sequence鍵盤・罫線・上下の無効スクロールバーを含む参照本文1,642,680画素の一致を確認した。初回候補では画素が一致した状態でControl＋F6が届かず、AppKitの直接配置ビューから主窓へキーを渡した。次の候補で独立方式の切替を確認し、共有方式では読み取り専用の文書にキー入力のフォーカスを与えて開いた直後の背面への復帰を修正した。[画素の照合](../../local/juce-retirement-dec01/appkit-native-reference-preview-proof.zMqF3N/preview-pixels-focus.json) · [初回候補の保管](../../local/external-storage/juce-retirement-native-reference-preview-first-candidate-2026-12-05.tsv) · [キー転送を追加した候補の保管](../../local/external-storage/juce-retirement-native-reference-preview-commands-candidate-2026-12-05.tsv)

標準ReleaseのCTest 160件と比較構成の159件が通過した。製品側81オブジェクトの `ApplicationCommandInfo`、`ApplicationCommandManager`、`ApplicationCommandTarget`、`KeyPressMappingSet` の外部参照は0件。リンク対象の製品側74オブジェクトの描画・文字・画像への直接参照と、描画ライブラリ140オブジェクトのJUCEヘッダー依存は0件だった。他の文書の編集用peerと共用入力が `juce_gui_basics` 5オブジェクト、`juce_graphics` 18オブジェクトを引き続き使用する。[候補、CTestとリンク監査](../../local/juce-retirement-dec01/appkit-native-reference-focus-signed.S6Uv2O/)

同じ候補でmacOSのメニューからWave Variationを7に変更し、設定、参照Projectの選択取消し、未保存時の終了取消しを照合した。設定のショートカットは5表示状態の80セルが先行と一致した。Waveの切り取り・貼り付けとUndo／Redoを操作し、保存した2つのWVPが先行と全バイト一致した。[メニュー、設定、Wave編集](../../local/juce-retirement-dec01/appkit-native-command-metadata-proof.HwZDVW/)

英語2×の共有・独立でSequenceとMuteの上下矢印、つまみ、操作後の描画を再試験した。Sequenceは57→58→57とドラッグ57→87.495、Muteは0→1→0。上下の矢印は両方式で操作前後に表示された。[SequenceとMuteの再試験](../../local/juce-retirement-dec01/appkit-native-reference-focus-rails.TSpMRp/)

署名済み候補268ファイル、参照Projectの検証513ファイル、コマンドの検証116ファイル、スクロールの検証113ファイルをCT2000X8へ保管した。コピーの署名と全ファイルのSHA-256を照合した。[アーカイブ台帳](../../local/external-storage/juce-retirement-native-reference-focus-2026-12-05.tsv)
