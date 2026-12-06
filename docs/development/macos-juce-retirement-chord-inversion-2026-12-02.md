# Chord Inversionの鍵盤と操作部品の描画退役

2026-12-02（日本時間）、段階2。Chord Propertiesの「Chord Inversion」で、4段の原位置と転回形の鍵盤、見出し、Next・Legal・PlayをReskiaで描いてAppKitに提示するようにした。白鍵と黒鍵の矩形・重ね順は比較構成と共用する。NextとPlayは同じ同梱SVGを使い、原位置で無効なLegalはチェックを黒く表示する従来の外観を引き継ぐ。操作部品が入力とアクセシビリティを受け持ち、候補移動とLegalの編集を既存の処理へ渡す。[パネル](../../apps/desktop/src/editors/ProducerProperties.cpp#L4088) · [鍵盤](../../apps/desktop/src/editors/HarmonyKeyboard.cpp)

## 候補と素材

先行候補はChord TrackのKeyを移行した `13186d52…`。同じ素材を候補ごとに独立した作業コピーで開いた。標準ReleaseのCTest 160件、比較構成159件が通過した。アドホック署名済みZIPを空の場所へ展開し、arm64と署名を確認した。共用の `PropertyFrame.cpp` のコンパイル依存にJUCEヘッダーは含まれない。標準の `HarmonyKeyboard.cpp` のコンパイル依存から `ReskiaRaster.h` と `IconAssets.h` を、未定義シンボルから `paintEditorRegion` と `drawControlIcon` を外した。[候補とハッシュ](../../local/juce-retirement-dec01/chord-inversion-verified.weSiXw/sha256) · [標準CTest](../../local/juce-retirement-dec01/chord-inversion-verified.weSiXw/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/chord-inversion-verified.weSiXw/compat-ctest.log) · [共用枠の依存](../../local/juce-retirement-dec01/chord-inversion-proof.09fh2l/paint-deps.txt) · [和声鍵盤の依存](../../local/juce-retirement-dec01/chord-inversion-proof.09fh2l/harmony-deps.txt) · [和声鍵盤のシンボル](../../local/juce-retirement-dec01/chord-inversion-proof.09fh2l/harmony-symbols.txt)

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `9ea8c341040a1746ae5914741da3841cc09d93fbdf8781012e0b5b68c4c7dbbf` |
| アドホック署名済みZIP | `4fd4a454f4c07d218600377c0ac3b66e5b657e1b55625186c7094ff09a4e01bc` |
| 入力 `Project2.pro` | `3fcfdd9226ce236f195123494bfbdf347bd22043f04b85f4abac6a671bc1765d` |
| 入力 `Segment1.sgp` | `f465437cf706b216aed8eb227be6831bef694bc3906b6d69e3c326f76c07b896` |

## 候補移動とLegal

`Segment1.sgp` の第2小節に表示される `2C#M` を選び、F11から「Chord Inversion」を開いた。原位置は4段ともLegalがチェック済みで無効。Level 1のLegalをクリックしても値を維持した。Nextを押している間は原位置を保持し、放すと右の鍵盤だけがF2、G♯2、C♯3へ進み、Legalが有効になった。フォーカスはNextに残った。Legalを外し、Undoでオン、Redoと保存後の別起動でオフを確認した。Undo、Redo、別起動ごとにNextで同じ転回形を表示して照合した。[操作手順](../../local/juce-retirement-dec01/chord-inversion-proof.09fh2l/inversion.py)

独立RIFF検査で、3840 tickのChordのLevel 1のマスクだけが `0x00ffffff` から `0x00fe0fe0` に変わった。4つのSubChordを保持し、他の3段の音、スケール、マスクと関係のないRIFFチャンクは入力と一致した。保存した `Segment1.sgp` のSHA-256は `c436248a1560d434f11d6e8fe8c1c0cb5d8e8e6415a9712630e4210f0362e141`。[独立RIFF検査](../../local/juce-retirement-dec01/chord-inversion-proof.09fh2l/verify-inversion-riff.py) · [検査結果](../../local/juce-retirement-dec01/chord-inversion-proof.09fh2l/inversion-riff-results.txt)

## 表示

英語1×／2×で32個のAX要素の矩形・状態・値が先行と一致した。通常2×の表示領域200,568画素中15,615にRGB差があった。通常1×は50,142画素中6,835だった。2×の最上段の原位置鍵盤は13,000画素中1,483に差があり、境界のサブピクセル描画を調整して最大チャンネル差を182から95へ下げた。NextとPlayの押下、第1転回形、Legalを外した状態も比較した。[英語の画面と診断](../../local/juce-retirement-dec01/chord-inversion-proof.09fh2l/verified-en/) · [英語の画素比較](../../local/juce-retirement-dec01/chord-inversion-proof.09fh2l/pixels-inversion-final-en.txt)

日本語1×／2×でも32個のAX要素が一致し、画素比較は英語と同じ結果だった。日英の保存SGPは先行候補と全バイト一致した。[日本語の診断PNG](../../local/juce-retirement-dec01/chord-inversion-proof.09fh2l/verified-ja/diagnostic.png) · [日本語の画素比較](../../local/juce-retirement-dec01/chord-inversion-proof.09fh2l/pixels-inversion-final-ja.txt)

## 診断とサーフェスの復旧

`PRODUCER_CHORD_INVERSION_SURFACE_FAILURE=initial` はAppKitの状態表示、`resize` は2×→1×→2×で前フレームを保持したことをログに記録した。初回の復旧後と倍率往復後の1×／2×で、鍵盤と操作部品の領域が通常時と全画素一致した。両試行で候補移動、Legal、Undo／Redo、保存・別起動を確認し、保存SGPは通常時と全バイト一致した。[障害と復旧後の画素比較](../../local/juce-retirement-dec01/chord-inversion-proof.09fh2l/pixels-inversion-faults.txt)

## 試聴、WAVと保管

編集前の第1転回形でLevel 1のPlayを押した。48 kHzのCore Audio callbackの既定音色で、試聴中のサンプル生成84,691フレーム、非ゼロ72,991フレーム、ピーク0.040508940815926が先行と一致した。停止後のピーク、ルーティングと監視の欠落は0。試聴前後のProject一式のハッシュは一致した。さらにLegalを変更した保存Projectで0〜6,144 tickを48 kHzステレオ16-bit WAVに書き出した。203,689フレームが先行と全バイト一致し、SHA-256は `f52f9f7278110f5cfbb22487560975d398bad619a23a20ce44dbe766245fef69`。音響録音・聴取と倍率の異なる物理ディスプレイ間の移動は統合試験へ引き継ぐ。[試聴のCore Audio記録](../../local/juce-retirement-dec01/chord-inversion-proof.09fh2l/verified-en/audition.json) · [WAVと試聴の照合](../../local/juce-retirement-dec01/chord-inversion-proof.09fh2l/verified-audio.log)

署名済み候補、再現素材、画像、保存SGP、WAVと試聴記録をCT2000X8に保管した。コピー先の署名、保存値、画像、音声と全ファイルのSHA-256を照合した。[保管台帳](../../local/external-storage/juce-retirement-chord-inversion-2026-12-02.tsv)

同じChordの「Chord/Scale」を開き、Chord Nameの `M` とLevel 1の48鍵を次の比較基準に採取した。表示前後で保存済みProject一式のハッシュが一致した。[次の画面](../../local/juce-retirement-dec01/chord-inversion-proof.09fh2l/verified-en/chord-scale.png) · [AX記録](../../local/juce-retirement-dec01/chord-inversion-proof.09fh2l/verified-en/chord-scale.ax)
