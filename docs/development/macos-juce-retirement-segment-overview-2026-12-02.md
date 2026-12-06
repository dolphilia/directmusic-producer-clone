# Segment Propertiesの名前・Length・Initial Tempoの描画退役

2026-12-02（日本時間）、段階2。標準Releaseの「セグメント」タブでは、名前とInitial Tempoを `ClassicTextInput` のAppKit欄に移した。名前とInitial Tempoのラベル、Lengthラベルとボタンは `SegmentOverview` がReskiaで描き、浮動PropertiesのAppKit窓に提示する。Lengthのクリック・キー入力・AX、Lengthダイアログと文書の更新は既存の処理が仲介する。他の共通行と比較構成は従来の部品を使う。[フォームの実装](../../apps/desktop/src/editors/ProducerProperties.cpp) · [AppKit入力](../../apps/desktop/src/appearance/ClassicTextInput_mac.mm)

## 候補と素材

先行は `65827bab…`。同じ素材の作業コピーを開き、環境変数で窓や描画経路を指定せず、展開した候補を起動した。実行ログで `Properties window: AppKit` を確認した。標準ReleaseのCTest 160件と比較構成159件が通過した。`ClassicTextInput_mac.mm` と `ClassicButtonPaint.cpp` のコンパイル依存にJUCEヘッダーは含まれない。[候補とハッシュ](../../local/juce-retirement-dec01/segment-overview-final.UgeWLI/sha256) · [標準CTest](../../local/juce-retirement-dec01/segment-overview-final.UgeWLI/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/segment-overview-final.UgeWLI/compat-ctest.log) · [コンパイル依存](../../local/juce-retirement-dec01/segment-overview-accepted.G1UB01/paint-deps.txt)

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `2d0507c8e3d779e41d11d431dd7177f90266fa7160fcdb504964539a68fdbdd4` |
| アドホック署名済みZIP | `b698aad4f27959fd12fbec804ee33c870dab3692d50bf2999a0baf4d4817905c` |
| 入力 `Start Length Proof.pro` | `1e606e0a1fc0083d823e0f39a9f1445b55add266bcb95c15b819166847c44204` |
| 入力 `Segment1.sgp` | `65f0ff1b8dccdb41a8c3e5e077643773d197407848331d4ac200d877ec890b32` |

## 操作と保存

`Start Length Proof.pro` のSegment1で浮動Propertiesを開く。名前は `Cancelled name` をEscで取り消し、`Segment Preview` をTabで確定した。Lengthは21小節で開いてEscで戻り、もう一度開いて上矢印とReturnで22小節にした。LengthからShift＋Tabで名前、TabでLengthとStart Barへ移り、開始の各欄とExtendを通ってInitial Tempoへ移動した。Initial TempoからShift＋TabでExtendへ戻った。[再現手順](../../local/juce-retirement-dec01/segment-overview-accepted.G1UB01/overview-actions.zsh) · [英語のAXと画面](../../local/juce-retirement-dec01/segment-overview-accepted.G1UB01/native/) · [日本語のAXと画面](../../local/juce-retirement-dec01/segment-overview-accepted.G1UB01/native-ja/)

Initial Tempoに `131.5` を入力してTabで離れると下書きの表示が残り、`137.25` をReturnで確定した後のUndoで `120.00` に戻った。Redoと別起動では `137.25`、名前 `Segment Preview`、Length 22小節、Start Bar 2を確認した。日英の保存SGPは先行と全バイト一致し、SHA-256は `7fb3b37f4b99c0f87d71a863d163d2603659803b3b2126a691679934e1c914cb`。独立したRIFF検査で `UNAM` の名前、`segh` の長さ67,584 tick、`tetr` の先頭137.25 BPMだけが変わり、開始3,072 tickを保持したことを確認した。[保存ハッシュ](../../local/juce-retirement-dec01/segment-overview-accepted.G1UB01/save.sha256) · [独立RIFF検査](../../local/juce-retirement-dec01/segment-overview-accepted.G1UB01/riff.json)

Treeで編集中と異なるSegment2を選ぶとLengthが無効になり、Segment2を開くと操作できた。`0:05:001` のボタンから開いたダイアログでClocktimeと各桁を確認した。EscでLengthへ戻り、作業コピーのSegment2は入力素材と全バイト一致した。[別文書とClocktime](../../local/juce-retirement-dec01/segment-overview-accepted.G1UB01/document-context/)

## 表示と障害復旧

名前、LengthとInitial Tempoのラベル・ボタンのAX矩形は先行と一致した。2つのAppKit入力欄のAX矩形は四辺を1 ptずつ広げた。初期状態の6領域を比較したところ、英語は1×で24,456画素中1,380、2×で97,824画素中3,754に差があり、日本語はそれぞれ1,450と4,110だった。差は文字の字形、アンチエイリアスとLengthの縁に現れた。`--snapshot-properties` で日英の診断PNGを採取した。[英語1×](../../local/juce-retirement-dec01/segment-overview-accepted.G1UB01/geometry-en-1x.txt) · [英語2×](../../local/juce-retirement-dec01/segment-overview-accepted.G1UB01/geometry-en-2x.txt) · [日本語1×](../../local/juce-retirement-dec01/segment-overview-accepted.G1UB01/geometry-ja-1x.txt) · [日本語2×](../../local/juce-retirement-dec01/segment-overview-accepted.G1UB01/geometry-ja-2x.txt)

`PRODUCER_SEGMENT_OVERVIEW_SURFACE_FAILURE=initial` で初回作成を失敗させるとAppKitに状態が表示され、`resize` で2×→1×→2×の途中を失敗させると直前のReskiaフレームが保持された。両方の復旧後にInitial Tempoへ `0` を入力して警告を閉じ、`120.00` を確認した。新経路では `127.5` の下書きをEscで直前の確定値に戻せる。先行のTempo欄にはこの復元処理がなかった。続けて `129.75` を確定した。[初回失敗](../../local/juce-retirement-dec01/segment-overview-accepted.G1UB01/failure-initial/) · [倍率変更失敗](../../local/juce-retirement-dec01/segment-overview-accepted.G1UB01/failure-resize/)

## 日本語入力とInfoの回帰

macOSの日本語ローマ字入力で、名前の「あこ」の変換中とEscによる `Segment1` への復元を確認した。再入力後の最初のReturnで変換を確定し、次のReturnで文書の名前とPropertiesの見出しを更新した。終了時に元のABC入力ソースへ戻した。共用するInfoのSubjectではEscでの復元、Tabで確定してAuthorへ移ること、保存と別起動を再試験した。Subjectだけを変更したSGPは先行と全バイト一致した。[IMEの記録](../../local/juce-retirement-dec01/segment-overview-accepted.G1UB01/name-ime/) · [Infoの回帰](../../local/juce-retirement-dec01/segment-overview-accepted.G1UB01/info-regression/)

## 音声の照合

保存した2候補の作業コピーで開始位置の直後に確認用の2音を置いた。3,072〜9,216 tickを48 kHzで書き出したWAVは全バイト一致し、SHA-256は `64c5697947b73cbff60444d045c740a35c1af525c9dea97ec6a4cc665f75665c`。最終候補の48 kHz Core Audio callbackで最初の区間の発音27,645フレームと両Stop後の無音を確認した。音響録音と聴取は統合試験に引き継ぐ。[確認用音符の生成](../../local/juce-retirement-dec01/segment-overview-accepted.G1UB01/add-audio-signal.cpp) · [範囲WAVの照合](../../local/juce-retirement-dec01/segment-overview-accepted.G1UB01/audio.log) · [Core Audioの結果](../../local/juce-retirement-dec01/segment-overview-accepted.G1UB01/audio/native/core.json)

署名済み候補、入力素材と検証資料をCT2000X8に保管した。コピー先の署名、保存SGP、範囲WAVと全ファイルのSHA-256を照合した。[保管台帳](../../local/external-storage/juce-retirement-segment-overview-2026-12-02.tsv)
