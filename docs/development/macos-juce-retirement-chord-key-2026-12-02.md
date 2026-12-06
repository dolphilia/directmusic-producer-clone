# Chord TrackのKey入力と和声鍵盤の描画退役

2026-12-02（日本時間）、段階2。Chord Track PropertiesのKey Root、Key Signatureと下段の数値・16進欄をAppKit入力に移した。上段のラベル、スピン、Sharps／Flatsと下段のラベルはReskiaで描く。Chord、Scale、Track Key Scaleで共用する `HarmonyKeyboard` は白鍵、黒鍵、選択、ルート、押下、フォーカスをReskiaで描き、既存のキー部品に入力とアクセシビリティを残す。下段のKey Rootでは範囲ラベルのダッシュをUTF-8で渡し、英語の文字化けと日本語の翻訳キーの不一致を解消した。[Keyフォームと入力の接続](../../apps/desktop/src/editors/ProducerProperties.cpp) · [共用鍵盤](../../apps/desktop/src/editors/HarmonyKeyboard.cpp)

## 候補と素材

先行候補はグループページを移行した `2533d452…`。候補ごとに独立したProjectの作業コピーに同じ操作を行った。標準ReleaseのCTest 160件、比較構成159件が通過した。アドホック署名済みZIPを空の場所へ展開し、arm64と署名を確認した。共用の `PropertyFrame.cpp` のコンパイル依存にJUCEヘッダーは含まれない。[候補とハッシュ](../../local/juce-retirement-dec01/chord-key-final.OKgP7h/sha256) · [標準CTest](../../local/juce-retirement-dec01/chord-key-final.OKgP7h/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/chord-key-final.OKgP7h/compat-ctest.log) · [コンパイル依存](../../local/juce-retirement-dec01/chord-key-proof.2U5OUR/paint-deps.txt)

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `13186d523308eabd87b12bfd804d57cd1dc3e872bc8ad0f611bfe75535525889` |
| アドホック署名済みZIP | `b507d95e1150e60db55f9900c702c7b233442c4f7506f08b23d6ecc434de835d` |
| 入力 `Project2.pro` | `3fcfdd9226ce236f195123494bfbdf347bd22043f04b85f4abac6a671bc1765d` |
| 入力 `Segment1.sgp` | `f465437cf706b216aed8eb227be6831bef694bc3906b6d69e3c326f76c07b896` |

## Keyの操作と保存

`Project2.pro` の `Segment1.sgp` でChordトラックの名前側の見出しを選び、F11から「Key」を開いた。英語1×／2×を確認し、浮動窓の高さを200から385 ptへ広げて数値欄と鍵盤を表示した。初期値のDb、Key Signature 1、Flatsから、TabとShift＋Tab、入力のEsc、上下ボタンでDb→D→Db、入力によるG、SharpsとKey Signature 2を確認した。鍵盤でEを切り替えた後、下段でKey Scaleを `555`、Key Rootを `3` に設定した。UndoでRoot 7、Redoと別起動でRoot 3を確認した。[操作手順](../../local/juce-retirement-dec01/chord-key-proof.2U5OUR/key.py) · [英語の操作と保存結果](../../local/juce-retirement-dec01/chord-key-proof.2U5OUR/native-final-en/) · [英語の診断PNG](../../local/juce-retirement-dec01/chord-key-proof.2U5OUR/native-final-en/diagnostic.png)

上段2欄のAppKit入力面は従来の外枠から上下左右に1 pt内側。上下ボタンと12鍵のAX矩形は先行と一致した。英語2×で枠と文字の領域43,056画素中4,128にRGB差があり、拡大した12鍵は60,368画素中80に差があった。[英語の画素比較](../../local/juce-retirement-dec01/chord-key-proof.2U5OUR/pixels-key-en.txt)

日本語でも1×／2×の入力・上下ボタン、Tab、取消し、Sharps／Flats、鍵盤、Undo／Redoと保存・別起動を確認した。上段と鍵盤の画素差は英語と同じだった。日英の保存SGPは全バイト一致した。[日本語の画素比較](../../local/juce-retirement-dec01/chord-key-proof.2U5OUR/pixels-key-ja.txt) · [日本語の診断PNG](../../local/juce-retirement-dec01/chord-key-proof.2U5OUR/native-final-ja/diagnostic.png)

保存SGPは先行候補と全バイト一致し、SHA-256は `c0701121e99bed0248c9cf969a9fdf741fc6f77409b5b7d82a9141aea953d2a4`。独立RIFF読取ではオフセット2036の `crdh` が `0x01000b5a` から `0x03000555` に変わり、他のバイトは入力を保持した。[独立RIFF検査](../../local/juce-retirement-dec01/chord-key-proof.2U5OUR/verify-key-riff.py)

## 診断とサーフェスの復旧

`PRODUCER_CHORD_KEY_SURFACE_FAILURE` と `PRODUCER_HARMONY_KEYBOARD_SURFACE_FAILURE` の `initial` で両面のAppKit状態表示を記録した。`resize` では2×→1×→2×で前フレームを保持したことをログで確認した。初回の復旧後は上段と鍵盤が通常時と全画素一致した。倍率往復後も鍵盤60,368画素が一致し、上段43,056画素中1,667の最大RGB差は11だった。両試行の保存SGPは通常試行と全バイト一致した。[障害と復旧後の画素比較](../../local/juce-retirement-dec01/chord-key-proof.2U5OUR/key-fault-pixels.txt) · [復旧後の保存とRIFF検査](../../local/juce-retirement-dec01/chord-key-proof.2U5OUR/key-independent-results.txt)

## DLSを含むProjectの保存と音声

`S4 Integration.pro` の `Embedded.sgp` でChord TrackのKey Rootを12から3に変更し、保存と別起動を行った。保存SGPは先行候補と全バイト一致した。独立RIFF検査で `crdh` が `0x0cab5ab5` から `0x03ab5ab5` になり、スケールと他のバイトが入力と一致した。保存SGPのSHA-256は `68cd07b81b938123e3c592d1e0d9ee6d033c5eef2a5dcd4a8dba3ce8d28ed69b`。[操作と別起動](../../local/juce-retirement-dec01/chord-key-proof.2U5OUR/native-playable/) · [独立RIFF検査の結果](../../local/juce-retirement-dec01/chord-key-proof.2U5OUR/key-independent-results.txt)

この保存Projectから0〜6,144 tickを48 kHzのステレオWAVに書き出した。192,000フレームのWAVは両候補で全バイト一致し、SHA-256は `bf04ac8c0e183243478bdfdecaa0195b90b5d3b1bcc0c35bd82300534847aceb`。新候補の48 kHz Core Audio callbackでは初回18,000フレームのDLS生成、再演奏、停止後2回のピーク0を確認した。音響録音・聴取と倍率の異なる物理ディスプレイ間の移動は統合試験へ引き継ぐ。[WAVの照合](../../local/juce-retirement-dec01/chord-key-proof.2U5OUR/audio.log) · [Core Audioの結果](../../local/juce-retirement-dec01/chord-key-proof.2U5OUR/audio/native/core.json)

## 共用鍵盤と次の比較基準

`Segment1.sgp` の第2小節にある `2C#M` の表示を英語2×で選び、F11からChord Propertiesを開いた。4段それぞれの48鍵のChordと12鍵のScale、計240鍵のAX矩形と選択状態が一致した。表示画素の差は各段のChordで25,064画素中186、Scaleで6,032画素中78だった。次に移行する「Chord Inversion」も開き、Level 1のNextとPlayが有効、Legalがチェック済みで無効の状態を確認した。両画面を開いた前後でProject一式のハッシュは一致した。[共用鍵盤の画素・AX比較](../../local/juce-retirement-dec01/chord-key-proof.2U5OUR/shared-keyboard-pixels.txt) · [Chord Inversionの比較基準](../../local/juce-retirement-dec01/chord-key-proof.2U5OUR/native-shared-event/inversion-baseline.png)

署名済み候補、再現素材、画面と保存SGP、WAVと実機再生ログをCT2000X8に保管した。コピー先の署名、保存値、画像、音声と全ファイルのSHA-256を照合した。[保管台帳](../../local/external-storage/juce-retirement-chord-key-2026-12-02.tsv)
