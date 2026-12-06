# Chord/Scaleの入力と本文のJUCE描画退役

2026-12-02（日本時間）、段階2。Chord Propertiesの「Chord/Scale」で、Chord Name、Positionと数値・16進欄をAppKitへ移した。標準構成ではルート表示、半音移調の上下ボタン、Sharps／Flats、Levelの見出し、Signpostのルート枠と試聴ボタンをReskiaで描く。Play ModeとSubChord Levelは共用のReskiaコンボを使う。鍵盤、移調と綴りのコマンド、文書履歴は共用する。比較構成では従来の表示部品を使う。[Propertiesの実装](../../apps/desktop/src/editors/ProducerProperties.cpp#L4307)

## 候補と素材

先行候補はChord Inversionを移行した `9ea8c341…`。作業コピーを候補と試行ごとに分けた。標準ReleaseのCTest 160件と比較構成159件が通過した。アドホック署名済みZIPを空のディレクトリに展開し、arm64実行ファイルと署名を確認した。[候補とハッシュ](../../local/juce-retirement-dec01/chord-scale-final.Wg9QPQ/sha256) · [標準CTest](../../local/juce-retirement-dec01/chord-scale-final.Wg9QPQ/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/chord-scale-final.Wg9QPQ/compat-ctest.log)

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `368c37d424862dca37f44d81e1a5c8f8facd01f9f124922287560a98102d8ca4` |
| 署名済みZIP | `add4188dbf73a1ab7ab42e64667643899a9ff7154c3107aa1f14fe9a1085e3e5` |
| 入力 `Project2.pro` | `3fcfdd9226ce236f195123494bfbdf347bd22043f04b85f4abac6a671bc1765d` |
| 入力 `Segment1.sgp` | `f465437cf706b216aed8eb227be6831bef694bc3906b6d69e3c326f76c07b896` |
| 入力 `StylePlayer Proof.pro` | `0bfb8ef30a4809a1c4251321ff568c3e4bb277f6dd4678e1565ac27046b99534` |
| 入力 `C to G.cdp` | `88d857742de89268ca45880d2544072e3895e472aa62427c3d07ff549d294ff7` |

## Segmentの入力と表示

`Project2.pro` のTreeから `Segment1.sgp` を開き、第2小節の `2C#M` を選んでF11から「Chord/Scale」を開いた。英語版でTabによりChord NameからSharpsに進んだ。AppKitの欄で入力中の名前をEscで `M` に戻し、`月の和音` をReturnで確定した。Flatsでは `2Db`、Sharpsでは `2C#` を表示した。上ボタンは押下中の値を維持し、放したとき `2D` に進んだ。Level 1の白鍵E2を切り替え、Undoでオフ、Redoでオン、保存後の別起動で名前・ルート・鍵を復元した。[実行手順](../../local/juce-retirement-dec01/chord-scale-proof.iMOCao/scale.py) · [英語の画面とAX](../../local/juce-retirement-dec01/chord-scale-proof.iMOCao/native-en/)

保存した `Segment1.sgp` は先行と全バイト一致し、SHA-256は `f6e315a1a59eb853a86e3106884e852146282afa65167613a669217abac9b81c`。独立RIFF検査では3,840 tickのChordだけが変わり、UTF-16の名前と4段のルート13→14、Level 1の和音マスク `0x91`→`0x95` を確認した。その他の和音マスク、スケールと転回指定、RIFFチャンクを保持した。[RIFF検査](../../local/juce-retirement-dec01/chord-scale-proof.iMOCao/verify-scale-riff.py) · [先行候補の検査結果](../../local/juce-retirement-dec01/chord-scale-proof.iMOCao/baseline-riff.txt)

英語の拡張した2×の窓で、ルート、上下ボタン、ラジオ、Levelラベル、鍵盤の249件のAX値と矩形が一致した。鍵盤の134,408画素はすべて一致した。見出しの28,688画素中1,739、Levelラベル帯の12,296画素中339に差があった。名前と選択欄はAppKitと共用コンボの文字位置・文字寸法を用いた。[英語2×のAXと画素比較](../../local/juce-retirement-dec01/chord-scale-proof.iMOCao/pixels-english-expanded.txt)

日英の1×／2×で同じ249件のAX値と矩形を照合した。日本語の900 ptのメイン窓からも同じ編集を保存して別起動し、日英両候補のSGPが全バイト一致した。日本語入力ソースを使い、キー入力の未確定文字 `あこ` を表示し、Escで `M` へ戻した。Project一式のハッシュを保持し、試験前の入力ソースを復元した。[英語1×の画素](../../local/juce-retirement-dec01/chord-scale-proof.iMOCao/pixels-english-1x.txt) · [日本語1×の画素](../../local/juce-retirement-dec01/chord-scale-proof.iMOCao/pixels-japanese-1x.txt) · [日本語2×の画素](../../local/juce-retirement-dec01/chord-scale-proof.iMOCao/pixels-japanese-2x.txt) · [IMEの画面](../../local/juce-retirement-dec01/chord-scale-proof.iMOCao/native-ja-final/ime-composition.png) · [取消し](../../local/juce-retirement-dec01/chord-scale-proof.iMOCao/native-ja-final/ime-cancelled.ax)

英語2×でSubChord Levelを開いてEscを押し、Level 1と選択欄へのフォーカスを保持した。候補をキーでLevel 2へ進め、Play ModeをSoundからSilentに変更した。UndoでSoundを復元して保存し、入力Projectと全バイト一致した。[一覧の操作と保存](../../local/juce-retirement-dec01/chord-scale-proof.iMOCao/options-native/)

## 診断とサーフェスの復旧

英語2×で浮動Propertiesの診断PNGを取得した。`PRODUCER_CHORD_SCALE_SURFACE_FAILURE=initial` はAppKitの状態表示、`resize` は倍率を2×から1×へ変更したときの直前フレーム保持をログに記録した。両方で倍率を戻してから編集・履歴・保存・別起動まで続けた。[診断PNG](../../local/juce-retirement-dec01/chord-scale-proof.iMOCao/native-en/diagnostic.png) · [初回失敗のログ](../../local/juce-retirement-dec01/chord-scale-proof.iMOCao/native-fault-initial/runtime.log) · [倍率変更時のログ](../../local/juce-retirement-dec01/chord-scale-proof.iMOCao/native-fault-resize/runtime.log)

復旧後の1×、2×、拡張後の2×で、本文と鍵盤の比較領域は通常時と全画素一致した。保存SGPも通常時と全バイト一致した。[復旧後の画素比較](../../local/juce-retirement-dec01/chord-scale-proof.iMOCao/pixels-faults.txt)

## ChordMapと音声

`StylePlayer Proof.pro` の `C to G.cdp` を使った。Signpost表の `1GM` をダブルクリックし、上ボタンで読み取り専用ルートを `1G#` に変更した。フォーカスがルートに戻り、下キーで `1G` に戻った。Signpostを `Signpost Proof` に改名した。Chord Pathの `1GM` ノードは作業コピーでEnd Signpostに切り替え、ノード本体のドラッグとF11から浮動Propertiesを開き、`Node Proof` に改名した。保存と別起動後に両方のPropertiesを開き直し、名前を個別に確認した。変更されたファイルは `C to G.cdp` のみで、保存値は先行と全バイト一致した。SHA-256は `e583e326d657fb9a888c7d14148d0ebd1ff1cc476c2f77cdc9efb412bd370c3f`。[ChordMapの試験手順](../../local/juce-retirement-dec01/chord-scale-proof.iMOCao/map-scale.py) · [別起動後のノード](../../local/juce-retirement-dec01/chord-scale-proof.iMOCao/map-native-verified/node-restored.ax) · [別起動後のSignpost](../../local/juce-retirement-dec01/chord-scale-proof.iMOCao/map-native-verified/signpost-restored.ax)

SignpostのPlayを押し、48 kHzのCore Audio callbackでサンプル生成78,055フレーム、うち非ゼロ67,359フレーム、ピーク0.070568561553955を確認した。すべて先行と一致し、自然停止後のピーク、ルーティング欠落、監視欠落は0だった。編集済みSegmentの0〜6,144 tickを48 kHzステレオ16-bit WAVに書き出し、203,689フレームが全バイト一致した。SHA-256は `f52f9f7278110f5cfbb22487560975d398bad619a23a20ce44dbe766245fef69`。音響録音・聴取と倍率の異なる物理ディスプレイ間の移動は統合試験へ引き継ぐ。[試聴のCore Audio記録](../../local/juce-retirement-dec01/chord-scale-proof.iMOCao/map-native-verified/map-audition.json) · [範囲WAVの比較](../../local/juce-retirement-dec01/chord-scale-proof.iMOCao/range-audio.log)

署名済み候補、素材、画像、保存SGP・CDP、WAVと試聴記録をCT2000X8に保管した。コピー先の署名と、検証資料830ファイル、候補132ファイルのSHA-256を照合した。[保管台帳](../../local/external-storage/juce-retirement-chord-scale-2026-12-02.tsv)

## 次の比較基準

同じChord Pathで `1CM Connection 1` の端子を選び、F11で「Connection Properties」を開いた。英語1280 pt・2×で、固定モードのWeight 75、無効なMin／Max Beatsと両スピンを記録した。Chord Pathの空白からF11でChordmap Propertiesを開き、Variableを選んだ。同じ接続を開くと、Weight 75と有効なMin 1／Max 8を表示した。試験後もディスク上のProjectとCDPのSHA-256は入力と一致した。[固定モードの画面](../../local/juce-retirement-dec01/chord-connection-proof.poKtP9/baseline/fixed.png) · [可変モードの画面](../../local/juce-retirement-dec01/chord-connection-proof.poKtP9/baseline/variable.png) · [採取手順](../../local/juce-retirement-dec01/chord-connection-proof.poKtP9/connection.py)
