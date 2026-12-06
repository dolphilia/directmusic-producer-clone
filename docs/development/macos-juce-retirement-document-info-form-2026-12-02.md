# Segment・ToolGraph・ContainerのInfoの描画退役

2026-12-02（日本時間）、段階2。標準Releaseの `DocumentInfoForm` がInfoのラベル、Version見出し、破損Versionの警告とEdit GUIDボタンをReskiaで描き、浮動PropertiesのAppKit窓に提示する。Subject・Author・Copyright、Version 1〜4、複数行のInformationと読み取り専用のGUID・Fileは既存のAppKit入力を使う。Edit GUIDのボタンは同じ位置とフォーカス順を保ち、ボタンのイベント、GUIDダイアログを閉じる処理と文書コマンドを既存ホストへ渡す。比較構成は従来のラベルとボタンを描く。[フォームとフォーカスの実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

## 候補と素材

先行候補はSegmentタブ移行後の `2d0507c8…`。同じ素材の作業コピーを使い、描画と窓の切替用環境変数を指定せず浮動Propertiesを開いた。標準160件、比較159件のCTestが通過した。[候補のハッシュ](../../local/juce-retirement-dec01/document-info-form.5qVXEd/sha256) · [標準CTest](../../local/juce-retirement-dec01/document-info-form.5qVXEd/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/document-info-form.5qVXEd/compat-ctest.log)

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `db1954b68858d75f34151f577d86706e1ab00a961ffe8b2e9c7565ef6f1f85d5` |
| アドホック署名済みZIP | `129ea8a4f7666b0a131c2f85d71f86d3f1e2cd6042132f6bb5e998fd56f0f86a` |
| 入力 `Start Length Proof.pro` | `1e606e0a1fc0083d823e0f39a9f1445b55add266bcb95c15b819166847c44204` |
| 入力 `Segment1.sgp` | `65f0ff1b8dccdb41a8c3e5e077643773d197407848331d4ac200d877ec890b32` |
| 入力 `Container ToolGraph Proof.pro` | `6aebb1dced38a4d164833eb03b2f507edd99b41a1ac4e3111462f2956713312a` |
| 入力 `Velocity Order.tgp` | `ed2ae6ff33b669035cbfad286624f18d42186f03b11272a8950fea1aaffb5682` |
| 入力 `Showcase.cop` | `3e916c025448bea2a7188d27f305ee31fcbf6d2ac0df06ba6859eaf88135c812` |

## SegmentのInfo

`Start Length Proof.pro` のSegment1で浮動PropertiesのInfoを選んだ。Version 4からTabでEdit GUID、Informationへ移り、Shift＋TabでEdit GUIDへ戻った。Spaceでダイアログを開き、生成前の無効なOKと生成後の有効状態を確認した。Escで生成を取り消すとEdit GUIDにフォーカスが戻り、SGPは入力と全バイト一致した。標準経路のEdit GUIDは共用ボタンと同じSpace操作を使う。[再現手順](../../local/juce-retirement-dec01/document-info-proof.bOVxI2/info-actions.zsh) · [英語の操作記録](../../local/juce-retirement-dec01/document-info-proof.bOVxI2/candidate-en/)

Subjectの試し入力をEscで取り消し、`Metadata Surface` をTabで確定した。Version 4に `54321` を入力し、Informationの2行をCommand＋Returnで確定した。Undo／Redoと保存・別起動で3項目を照合した。日英の保存SGPは先行と全バイト一致し、SHA-256は `c3869e55ad8accda3e25c43164d8f1545105744000b63fd3c8c61fc9b311a56c`。独立したRIFF読取では `UNFO/USBJ`、`UNFO/UCMT`、`vers` だけが変わった。Versionは `1.0.0.54321` だった。[英語のRIFF検査](../../local/juce-retirement-dec01/document-info-proof.bOVxI2/segment-en-riff.json) · [日本語のRIFF検査](../../local/juce-retirement-dec01/document-info-proof.bOVxI2/segment-ja-riff.log)

ラベル5件とEdit GUIDのAX矩形は日英1×／2×で先行と一致した。1×の11,328画素中、英語1,378と日本語1,612、2×の45,312画素中、英語3,183と日本語5,050に字形とボタンの縁の差があった。`--snapshot-properties` でAppKitから日英の診断PNGを採取した。[英語1×](../../local/juce-retirement-dec01/document-info-proof.bOVxI2/en-1x-geometry.txt) · [英語2×](../../local/juce-retirement-dec01/document-info-proof.bOVxI2/en-2x-geometry.txt) · [日本語1×](../../local/juce-retirement-dec01/document-info-proof.bOVxI2/ja-1x-geometry.log) · [日本語2×](../../local/juce-retirement-dec01/document-info-proof.bOVxI2/ja-2x-geometry.log)

日本語ローマ字入力で件名の「あこ」の変換中の表示、Escによる空欄への復元、再入力後にReturnとTabで確定して作成者へ移ることを確認した。初回採取でIME切替後に試験窓のAX取得が失敗したため、入力ソースをABCへ戻してから、窓の正確なタイトルで再取得した。試験後の入力ソースもABCだった。[IMEの操作記録](../../local/juce-retirement-dec01/document-info-proof.bOVxI2/info-ime-retry/)

## 破損値と描画障害

`vers` を4バイトにした作業コピーでVersion 4欄が空の読み取り専用になり、警告が表示された。Save File後は破損素材のバイトを保持した。`PRODUCER_DOCUMENT_INFO_SURFACE_FAILURE=initial` では初回失敗時にAppKitの状態表示へ進んだ。`resize` では2×→1×→2×の途中で直前のReskiaフレームを保持した。両方の復旧後にSubjectの入力・Tab確定・保存を確認した。描画に使う `ClassicButtonPaint.cpp` と `PropertyFrame.cpp` のコンパイル依存にJUCEヘッダーは含まれない。[破損Version](../../local/juce-retirement-dec01/document-info-proof.bOVxI2/malformed-version/) · [初回失敗](../../local/juce-retirement-dec01/document-info-proof.bOVxI2/failure-initial/) · [倍率変更での失敗](../../local/juce-retirement-dec01/document-info-proof.bOVxI2/failure-resize/) · [コンパイル依存](../../local/juce-retirement-dec01/document-info-proof.bOVxI2/paint-deps.txt)

## ToolGraphとContainer

`Container ToolGraph Proof.pro` の `Velocity Order.tgp` は英語、`Showcase.cop` は日本語で共用フォームを開いた。Subject、Version 4、Informationの確定と取消し、履歴、保存と別起動を照合した。保存TGP `0eb7b2267501a88fb2fcc51ac7c975c2ca43d59f4de906bddc7163e878d3c889` と保存COP `356c46fff6b98f4dabefa6b5cae5a2903177cf78d4d2200d793f46b6e83eeee2` はそれぞれ先行と全バイト一致し、変更は対象文書のメタデータ3項目だった。Segmentを含め、メタデータ試験の同じProjectの他ファイルは入力と一致した。[ToolGraphの操作と別起動](../../local/juce-retirement-dec01/document-info-proof.bOVxI2/candidate-toolgraph/) · [ToolGraphのRIFF検査](../../local/juce-retirement-dec01/document-info-proof.bOVxI2/toolgraph-riff.log) · [Containerの操作と別起動](../../local/juce-retirement-dec01/document-info-proof.bOVxI2/candidate-container/) · [ContainerのRIFF検査](../../local/juce-retirement-dec01/document-info-proof.bOVxI2/container-riff.log) · [Project内ファイルの検査](../../local/juce-retirement-dec01/document-info-proof.bOVxI2/project-files.json)

ToolGraphの別コピーでGUIDを生成して確定し、Edit GUIDにフォーカスが戻ることを確認した。主ウィンドウをクリックして文書に戻り、UndoとRedo後にそれぞれを保存した。Undo後は入力と一致し、Redo後は最初の確定結果と一致した。別起動で保存したGUIDを読み戻し、Escで元のボタンに復帰した。独立検査ではTGPのGUID 16バイト、Projectの対象 `filh` のオブジェクトGUIDと保存時刻が変わった。[GUIDの確定・履歴・別起動](../../local/juce-retirement-dec01/document-info-proof.bOVxI2/guid-candidate-key/) · [GUIDの独立検査](../../local/juce-retirement-dec01/document-info-proof.bOVxI2/guid-final-riff.txt)

Containerの浮動窓を325×228 ptに縮め、SubjectからTabで読み取り専用のGUID、Information、Fileへ進んだ。スクロール後にパスを全選択でき、文字入力後も同じパスとCOPを保持した。[狭いContainerの操作](../../local/juce-retirement-dec01/document-info-proof.bOVxI2/narrow-container/)

## 音声の照合

保存したSegmentの作業コピーに確認用の2音を置いた。3,072〜9,216 tickを48 kHzで書き出した範囲WAVは先行と全バイト一致し、SHA-256は `e3f20afd3c0ffd9a58c6b9845447a3a4f5745eb24572f954107c8945cfed04cb`。最終候補の48 kHz Core Audio callbackで最初の区間の発音28,157フレームと両Stop後の無音を確認した。音響録音と聴取は統合試験に引き継ぐ。[範囲WAVの照合](../../local/juce-retirement-dec01/document-info-proof.bOVxI2/audio.log) · [Core Audioの結果](../../local/juce-retirement-dec01/document-info-proof.bOVxI2/audio/candidate-en/core.json)

CT2000X8に署名済み候補、入力素材、保存結果と検証資料を保管した。コピー先の署名、保存SGP・TGP・COP、範囲WAVと全ファイルのSHA-256を照合した。[保管台帳](../../local/external-storage/juce-retirement-document-info-2026-12-02.tsv)
