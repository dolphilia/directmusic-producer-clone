# W98-21 HelpとFarm Demo

2026-11-29 JST。UTMのWindows 98 SE - Producer Trial、DirectMusic Producer 5.3.0.900、800×600 px・16ビット・96 DPI。Helpの文脈確認は独立した `C:\W98\W9821\QuickStart\` のheartlandを使った。ゲストのインストール先のdmusprod.chmはProducer配布媒体と全バイト一致。Farmは既存のMicrosoft配布資料のFarm.exe、READMEと実行用のresから23ファイルを作業コピーへ移し、ゲストのファイルすべてをSHA-256で照合した。コピー時だけ読み取り専用のISOを使い、その後に元のProducer CDを接続し直した。[Farmの入力SHA-256](../../local/evidence/win98-producer-screenshots/W98-21/2026-11-29/companion-inputs.sha256) · [ゲストのFarmとCHMのSHA-256](../../local/evidence/win98-producer-screenshots/W98-21/2026-11-29/guest-companion-and-help.sha256)

| 図ID | 操作と観測 |
| --- | --- |
| W98-21-010〜019、090、091 | MS-DOS Promptで `C:\W98\W9821\FarmGame` をカレントディレクトリとしFarm.exeを起動。DirectMusic Farm Demoの表示、Night、Cow、Bird、All Stopの押下保持と解放を採取した。保持中はボタンの縁が沈み、解放後に通常の縁へ戻った。画面で操作に対する描画を確認し、音の録音・聴取は行っていない。 |
| W98-21-030〜035 | ProducerのHelp → Contentsから独立したHelp窓。Contentsのルートを展開し、本文のOverviewリンクを開いた。Backでホーム、ForwardでOverviewへ進んだ。 |
| W98-21-036〜043、092 | Indexでtoolbarを入れ、Toolgraph Designer Windowを開く。SearchのTransport Controlsは14件で、先頭の結果から同名ページを開いた。Hideで本文のみの幅へ変わり、Showで検索結果を保持したまま左ペインが戻った。本文に写る旧画面は同梱Helpの掲載図。 |
| W98-21-044〜048 | heartlandでTreeにフォーカスしてF1を押すとProject Tree。Helpを閉じ、ルーラーへフォーカスしてF1を押すとSegment Designer Window。Helpを閉じると同じheartlandと位置線が見えた。 |
| W98-21-050〜051 | ゲストCドライブと接続したProducer CDのDドライブでStylePlayer.exeを検索したが見つからなかった。旧調査に記録されたStyle Libraryの格納先と、手元の配布資材にも実行ファイルがなかった。 |

この初回はStylePlayerの配布ファイル不足で中断した。W98-21-Sで旧調査と同じ配布物を再取得し、216ファイルを照合した上で、同じWindows 98 SE上でVersion 1.0の起動と代表操作を採取した。[W98-21-S StylePlayer](windows-98-producer-w98-21-s-2026-11-29.md) · [旧原版StylePlayerの実機記録](../../legacy/windows/docs/analysis/original-gui/ui-14-styleplayer-live.md)

## macOSで比較する箇所

HelpではContents／Index／Search、履歴ボタンが有効になる条件、Hide／Show、F1の選択文脈とエディターへの復帰を照合する。Farm相当の試聴画面では背景・効果音・Secondary・停止の入口と、押下中／解放後の見え方を比較する。語句の引用や図の使用時は同梱Helpの来歴を図索引で参照する。[MacのHelp](reconstruction-gui-help-2026-11-12.md) · [MacのFarm相当試聴](reconstruction-r7-farm-2026-11-12.md)

## 証拠と次の操作

原図31点、詳細3点。作業先は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/win98-producer-screenshots/W98-21/2026-11-29/`。保管先はCT2000X8の `archive/2026-11-29/scratch/win98-producer-screenshots/W98-21/2026-11-29/`。サイズとSHA-256を照合した。[図索引](../../local/evidence/win98-producer-screenshots/W98-21/2026-11-29/figure-index.jsonl) · [収録マニフェスト](../../local/evidence/win98-producer-screenshots/W98-21/2026-11-29/archive.sha256)

次はW98-22。独立した `C:\W98\W9822\QuickStart\QuickStart.pro` でheartlandと別のSegmentを開く。文書切替とProperties／Transportの対象を採った後、元の媒体へ戻せる作業コピーで外部参照欠落と保存失敗を試す。
