# 埋め込みAudioPath Propertiesの描画退役

2026-12-02（日本時間）、段階2。埋め込みAudioPathの浮動Propertiesで、AudiopathとInfoの背景、枠、ラベル、名前とGUIDの読み取り表示をReskiaへ移した。既存のAppKit窓とタブ、アクセシビリティの読み取り専用値、TreeとAudioPath Designerへの入口を引き継いだ。[実装](../../apps/desktop/src/editors/ProducerProperties.cpp#L2138)

## 候補と素材

比較にはChordMapの両Propertiesを移行した候補 `ab3bbb95…` を使い、実行ごとに別の作業コピーを用意した。標準ReleaseのCTest 160件と比較構成159件が通過した。署名済みZIPを空の場所へ展開し、arm64と署名を確認した。[候補とハッシュ](../../local/juce-retirement-dec01/embedded-audiopath.XT3HjY/sha256) · [標準CTest](../../local/juce-retirement-dec01/embedded-audiopath.XT3HjY/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/embedded-audiopath.XT3HjY/compat-ctest.log)

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `75d87e6ad87290d1d5980e3d5ea9219b92294d8adeda75dfc911b3a9b3d1e4f9` |
| 署名済みZIP | `972d35ef7fb3ac56676a83bc0790f3ab2db693ed5b079169b091af71b44ce520` |
| 入力 `Start Length Proof.pro` | `1e606e0a1fc0083d823e0f39a9f1445b55add266bcb95c15b819166847c44204` |
| 入力 `Segment1.sgp` | `0bf08fdf1a3b44ce0cf379fe2b43877521a483ec3096cad6c95a3902697e0ce8` |
| 入力 `Bus Routing Proof.pro` | `c012f4c53dcebf9d97d979c7019aba7baab1d06b17cf88f930b793777f9fd41b` |
| 入力 `Bus Cue.sgp` | `956f61de3d9b9a1da9b1ee3036d5f511dfb2088d994885bf25b57bccf0238055` |

## タブ、編集画面との往復と保存

`Start Length Proof.pro` のTreeで `Segment1.sgp` とその子の `Segment1` を展開した。AudioPathを選んでF11を押し、Audiopathの `Start Proof Embedded` とInfoの `{9BAE9542-BF7A-42C9-88F1-D487038C7DEB}` を確認した。両方ともAXでは読み取り専用の静的な値で、左右キーで表示とフォーカスが対応するタブに移った。InfoからTreeの親Segmentを選ぶとSegment Propertiesへ戻り、AudioPathを選び直すとAudiopathの名前を表示した。[操作手順](../../local/juce-retirement-dec01/embedded-audiopath-proof.CeseZI/audiopath.py) · [名前のAX](../../local/juce-retirement-dec01/embedded-audiopath-proof.CeseZI/native-en/audiopath-2x.ax) · [GUIDのAX](../../local/juce-retirement-dec01/embedded-audiopath-proof.CeseZI/native-en/info-2x.ax)

AudioPath Designerを開き、名前の入力をEscで取り消した後、`埋め込み経路 Ver.2` をReturnで確定した。開き直したPropertiesに新しい名前を表示し、InfoではGUIDを保持した。Designerを閉じて同じAudioPathのPropertiesへ戻ってもInfoの選択を保持した。Undoで元の名前、Redoと別プロセスで保存した名前を確認した。保存は親の `Segment1.sgp` に反映された。独立RIFF検査で、埋め込み `DMAP` の `UNFO/UNAM` のUTF-16名だけが変わり、GUIDと他のすべてのチャンクを保持したことを確認した。保存SGPのSHA-256は `b1075cc8676d04ed5d1134fbc345a377b382ac08c73c4988865de28706851e6c`。[別起動での名前](../../local/juce-retirement-dec01/embedded-audiopath-proof.CeseZI/native-en/restored-name.ax) · [独立RIFF検査](../../local/juce-retirement-dec01/embedded-audiopath-proof.CeseZI/verify-audiopath-riff.py) · [検査結果](../../local/juce-retirement-dec01/embedded-audiopath-proof.CeseZI/segment1-riff.txt)

英語1280 pt・1×／2×で、両タブの5件のAX要素の名前、値、矩形が一致した。2×では本文202,500画素中Audiopathの1,831画素とInfoの3,745画素にRGB差があり、いずれもラベルと値の領域に収まった。[AXと画素比較](../../local/juce-retirement-dec01/embedded-audiopath-proof.CeseZI/en-pixels-ax.txt) · [Infoの診断PNG](../../local/juce-retirement-dec01/embedded-audiopath-proof.CeseZI/native-en/diagnostic.png)

日本語900 ptでも1×／2×で5件のAX要素が一致した。左右キーでオーディオパスと情報を切り替え、Designerでの改名・取消し、Undo／Redo、保存と別起動を確認した。日英の標準候補と先行候補で保存SGPが全バイト一致した。[日本語のAXと画素比較](../../local/juce-retirement-dec01/embedded-audiopath-proof.CeseZI/ja-pixels-ax.txt) · [日本語の診断PNG](../../local/juce-retirement-dec01/embedded-audiopath-proof.CeseZI/native-ja/diagnostic.png)

## 診断と復旧

Infoの診断PNGは英語と日本語で取得した。実画面からタイトルバーを除くと、233,740画素の比較領域でRGB各成分の最大差は1だった。`PRODUCER_EMBEDDED_AUDIOPATH_PROPERTIES_SURFACE_FAILURE=initial` ではAppKitが初回失敗を状態表示に渡し、`resize` では2×から1×へ移るときに直前のフレームを保持した。復旧後は両タブの1×と2×で本文、ラベル、値の比較領域が通常時と全画素一致した。Designerとの往復、履歴、保存・別起動まで両試行で確認し、保存SGPは通常時と全バイト一致した。[診断PNGの画素比較](../../local/juce-retirement-dec01/embedded-audiopath-proof.CeseZI/diagnostic-pixels.txt) · [復旧後の比較](../../local/juce-retirement-dec01/embedded-audiopath-proof.CeseZI/recovery-pixels.txt) · [初回失敗のログ](../../local/juce-retirement-dec01/embedded-audiopath-proof.CeseZI/native-initial/runtime.log) · [倍率変更時のログ](../../local/juce-retirement-dec01/embedded-audiopath-proof.CeseZI/native-resize/runtime.log)

## 埋め込みルートの再演奏と書き出し

Rightだけを割り当てた `Bus Routing Proof.pro` の `Bus Cue.sgp` でも同じ操作を行った。改名後に保存したSGPは、埋め込みGUID `{DAE4D2CF-0C35-435C-A7CA-4135C370862A}` とルーティングを保持し、先行候補と全バイト一致した。SHA-256は `207d6874295cccd0b8d0b6eeef4ca43e0288bf9f96c60500cc93d8906dff9a6f`。[右バスの先行試験](macos-juce-retirement-audiopath-bus-form-2026-12-02.md#保存値と音声) · [保存値の独立検査](../../local/juce-retirement-dec01/embedded-audiopath-proof.CeseZI/bus-riff.txt)

別プロセスの48 kHz Core Audio callbackではDLS発音48,000フレーム、ピーク0.013011185452342、2秒で自然終了し、終了後のピーク、ルーティング欠落、外部コールバック欠落、描画期限超過は0だった。0〜3,072 tickの48 kHzステレオ16-bit WAVは96,000フレームで、左チャンネルの全サンプルが0、右チャンネルに信号があった。WAVは先行と全バイト一致した。SHA-256は `13d478ef5632c1e4b15b3723a813de239339aced07e6ccbaa729cf6b03ca3b97`。音響録音・聴取と倍率の異なる物理ディスプレイ間の移動は統合試験に引き継ぐ。[Core Audioの比較](../../local/juce-retirement-dec01/embedded-audiopath-proof.CeseZI/bus-playback-match.txt) · [範囲WAVの比較](../../local/juce-retirement-dec01/embedded-audiopath-proof.CeseZI/range-audio.log)

署名済み候補、素材、画面、保存SGPと範囲WAVをCT2000X8に保管した。コピー先の署名、検証資料1,122ファイルと候補132ファイルのSHA-256を照合した。[保管台帳](../../local/external-storage/juce-retirement-embedded-audiopath-2026-12-02.tsv)

## 次の比較基準

同じ候補で `Bus Routing Proof.pro` の独立 `Bus Study.aup` と `Bus Cue` の内蔵AudioPathからAudioPath Designerを開いた。英語1280 ptで、両方の名前欄に `Bus Study` を表示した。独立文書の名前欄は932×25 pt、その右にAssign to Primaryがあり、埋め込み文書の名前欄は1,078×25 ptだった。独立文書を1×／2×、埋め込みを2×で採取した。表示後もProjectと全素材のSHA-256が一致した。[独立文書の画面](../../local/juce-retirement-dec01/embedded-audiopath-proof.CeseZI/designer-reference/standalone-2x.png) · [埋め込みの画面](../../local/juce-retirement-dec01/embedded-audiopath-proof.CeseZI/designer-reference/embedded-2x.png) · [操作手順](../../local/juce-retirement-dec01/embedded-audiopath-proof.CeseZI/designer-survey.py)
