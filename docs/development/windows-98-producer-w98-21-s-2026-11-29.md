# W98-21-S StylePlayer

2026-11-29 JST。UTMのWindows 98 SE - Producer Trial、800×600 px・16ビット・96 DPI。既存のProducer用CDとゲストCドライブにはStylePlayer.exeが見つからなかったため、旧取得記録と同じ `dx90_directmusicproducer.exe` を再取得した。外側のCABと内部の `Essentials.exe` をmacOSで展開し、`DirectMusic Style Library` のStylePlayer.exe・説明書・187個のSTY・27個のCDMを読み取り専用ISOに収めた。ゲストでは216ファイルを `C:\W98\W9821S\Styles` にコピーし、データと実行ファイルが同じ場所にある状態で起動した。配布物とStylePlayer.exeは旧調査のSHA-256と一致し、ゲストに配置した216ファイルも取得元と全件一致した。[旧取得記録](../../legacy/windows/docs/acquisition-2026-10-02.md) · [配布物の掲載元](https://w2krepo.somnolescent.net/Audio/) · [今回の来歴](../../local/evidence/win98-producer-screenshots/W98-21-S/2026-11-29/source-provenance.txt) · [ゲストのSHA-256](../../local/evidence/win98-producer-screenshots/W98-21-S/2026-11-29/styleplayer-guest.sha256)

| 図ID | 操作と観測 |
| --- | --- |
| W98-21-S-010〜018、090、091 | MS-DOS PromptでStylesをカレントディレクトリとし、StylePlayer.exeを実行。画面表示まで十数秒かかった。初期選択はCountry Rock、Boogie、Default、Song、12 Measures、IntroとEndがオン。D'liver、Crazy Banjo、Sweet、Crazy Guitarの4ボタンを表示した。Playの保持中は縁が沈み、解放後はStopが有効になって青い進捗が増えた。D'liverを押下・解放しても主進捗は続き、Stop解放後に空になった。 |
| W98-21-S-020〜026 | Style候補の一覧でRを入力するとRageになり、一覧を表示したまま再生と4個の `No Motif` の無効表示へ移行した。この状態でEscを押すと候補一覧は閉じ、Rageが残った。ChordMap候補を確認。BandでDefault 2を選ぶと再生途中のバーが見え、ChordMapでNew Orleansを確定するとバーは左端付近になった。 |
| W98-21-S-027〜033、092 | Shapeの9候補を展開してSongからRisingへ変更。IntroとEndをそれぞれ解除し、Lengthを12から8に入力してTab。Re-Composeの押下保持と解放後に、同じ入力のまま進捗が再び増える画面を採取した。 |
| W98-21-S-034〜036、093 | Alt+Spaceでシステムメニューを開いてAbout StylePlayerを選択。モーダルの `StylePlayer Version 1.0` 表示と背面の無効化、終了後のMS-DOS Promptを採取した。 |

この回は再生進捗とボタンの反応を確認した。Motifの発音や合成された波形の実音録音・聴取は行っていない。検証後に元のProducer CDへ戻した。[Microsoft SDKのStylePlayer資料](https://documentation.help/DirectMusic/documentation.pdf) · [旧WindowsでのStylePlayer観測](../../legacy/windows/docs/analysis/original-gui/ui-14-styleplayer-live.md)

## macOSで比較する箇所

StylePlayer相当画面でStyle変更時の4つのMotif名と無効状態、Band変更とChordMap変更に対する再生位置、Intro／End、Length、Shape、再生成で保持する値を比較する。進捗と押下の比較は同じStyleを指定して行い、音の成否は実際の出力で確認する。[MacのStylePlayer](reconstruction-r5-styleplayer-2026-11-11.md) · [MacのStyle試聴](reconstruction-r5-style-audition-2026-11-11.md)

## 証拠

原図26点、詳細4点。CT2000X8に63ファイルを収録し、サイズとSHA-256を照合した。入力ISOと216ファイルの取得元・ゲスト両方の一覧を保管した。[図索引](../../local/evidence/win98-producer-screenshots/W98-21-S/2026-11-29/figure-index.jsonl) · [収録マニフェスト](../../local/evidence/win98-producer-screenshots/W98-21-S/2026-11-29/archive.sha256)
