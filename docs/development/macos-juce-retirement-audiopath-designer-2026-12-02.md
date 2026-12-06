# AudioPath Designerの名前と親画面の描画退役

2026-12-02（日本時間）、段階2。独立AUPとSegmentに埋め込まれたAudioPathのDesignerで、名前の入力とIMEをAppKitへ移した。14個の操作ボタン、ルーティング表とEffect Paletteの区切り、編集中でない名前の表示、埋め込みが外れた場合の案内をReskiaで描く。既存のボタンと区切りがクリック、ドラッグとAXを仲介し、名前は従来と同じ文書編集コマンドで確定する。比較構成はJUCEの入力・描画を使用する。[実装](../../apps/desktop/src/editors/AudioPathEditor.cpp#L1119)

## 候補と素材

比較候補は埋め込みAudioPath Propertiesの退役を受け入れた `75d87e6a…`。各試行で別のProject作業コピーを使った。比較素材では独立AUPをStereo Input、埋め込みをRightだけに設定してある。[先行候補の記録](macos-juce-retirement-embedded-audiopath-2026-12-02.md#次の比較基準)

署名済みZIPのSHA-256は `206c922e15d015e59ac7c264a1b80a7c5c5216597fb0b332a7a858944577719d`。空の場所に展開したarm64実行ファイルのSHA-256は `574088ff1ba73d5a6a267d8ba961fae3eebe8a928615144bc736e0e7a2430f5f`。展開先で署名を検証した。標準ReleaseのCTest 160件と比較構成159件が通過した。[候補とハッシュ](../../local/juce-retirement-dec01/audiopath-designer-diagnostic.UAubE0/sha256) · [標準CTest](../../local/juce-retirement-dec01/audiopath-designer-diagnostic.UAubE0/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/audiopath-designer-diagnostic.UAubE0/compat-ctest.log)

| 入力 | SHA-256 |
| --- | --- |
| `Bus Routing Proof.pro` | `c012f4c53dcebf9d97d979c7019aba7baab1d06b17cf88f930b793777f9fd41b` |
| `Bus Study.aup` | `50f80ac1294316403181fb3188e678be37f31de4cd42f886d2304a3e8e049bf1` |
| `Bus Cue.sgp` | `956f61de3d9b9a1da9b1ee3036d5f511dfb2088d994885bf25b57bccf0238055` |
| `Bus PCM.dlp` | `0618a03a9983600717f412e0de1411d98eb7b517b0d8cc15f083bb1b84e619cf` |

## 入力、区切りと子文書の切替

独立と埋め込みの両方をTreeから開いた。英語1280 ptと日本語900 ptで1×／2×を往復し、操作ボタンのAX名、矩形、有効状態を先行と照合した。独立は14個、埋め込みは13個だった。名前欄のAXはAppKitの `AXTextField` になり、矩形は先行の `AXTextArea` に対して各辺に1 pt広がった。文字と枠、フォーカスとホバーによる画素差は比較表に記録した。[AXと画素比較](../../local/juce-retirement-dec01/audiopath-designer-proof.34pp27/designer-final-pixels-ax.txt)

名前欄からTabでAssign to Primaryに移った。日本語IMEで未確定の「あこ」を表示し、Escで取り消した。ルーティング表の右端の区切りをドラッグして幅を広げ、元へ戻した。Route Propertiesのボタンを押して外へドラッグすると起動が取り消され、クリックでダイアログを開いてEscで閉じた。埋め込みAudioPathを解除すると案内を表示し、名前と操作ボタンが無効になった。Undoで名前と操作を復元し、Timelineへ戻ってPChannel 1を表示して横ズームの往復を確認した。[操作手順](../../local/juce-retirement-dec01/audiopath-designer-proof.34pp27/designer.py) · [埋め込みがない場合のAX](../../local/juce-retirement-dec01/audiopath-designer-proof.34pp27/final-notice/embedded-missing.ax) · [Timelineへの復帰](../../local/juce-retirement-dec01/audiopath-designer-proof.34pp27/final-notice/timeline-zoom-restored.png)

先行候補で `Bus Cue` の最大化した横Timelineを背後に置くと、Timelineの一部がDesignerのルーティング表の白い領域に残った。横TimelineのReskia面が祖先の表示と配置の変更を監視するように修正した。英語2×の同じ1,300×360画素の領域で、白以外の画素は先行候補の71,776から0になった。Segmentを再選択すると横Timelineの描画と操作が復帰し、背後のDesignerの編集可能なAX名前欄は表示されなかった。[比較結果](../../local/juce-retirement-dec01/audiopath-designer-proof.34pp27/routing-occlusion.txt) · [Timelineの修正](../../apps/desktop/src/editors/Timeline.cpp#L4039)

## 保存と音声

独立の名前を `独立経路 Ver.3`、埋め込みを `埋め込み経路 Ver.3` としてReturnで確定した。独立側は履歴を往復し、先にAUPだけ、その後に埋め込みを所有するSGPだけを保存した。両方を開き直し、別プロセスで改名後の値を読み戻した。先行と保存ファイルが全バイト一致した。独立RIFF検査では両方で `UNFO/UNAM` のUTF-16名だけが変わり、GUID `DAE4D2CF-0C35-435C-A7CA-4135C370862A` を含む残りのチャンクが一致した。保存AUPのSHA-256は `894e3d8a0771c4796a37f025a46279f9baa426edf1a4adc0de003dc7731907eb`、保存SGPは `cf6bd462014d26905a588ed23c0655bf0fe797d2cb1b6e486687131095afb256`。[保存データの独立検査](../../local/juce-retirement-dec01/audiopath-designer-proof.34pp27/designer-riff.txt)

Assign to Primaryを押した後は `Bus Cue.sgp` だけが変わった。保存された `DMAP` は独立AUPの `DMAP` と全内容が一致し、Undoの後に保存すると入力の全ファイルのSHA-256へ戻った。[割当とUndo](../../local/juce-retirement-dec01/audiopath-designer-proof.34pp27/final-assign.log) · [割当後のSGP](../../local/juce-retirement-dec01/audiopath-designer-proof.34pp27/final-assign/assigned.sgp)

改名した右ルートを別プロセスで再生した。48 kHzのCore Audio callbackでDLS発音48,000フレーム、ピーク0.013011185452342、2秒で自然終了し、終了後のピーク、ルーティング欠落、外部コールバック欠落、描画期限超過は0だった。0〜3,072 tickの範囲WAVは48 kHz・16-bitステレオ96,000フレームで、左は全サンプル0、右に信号があった。先行と全バイト一致し、SHA-256は `13d478ef5632c1e4b15b3723a813de239339aced07e6ccbaa729cf6b03ca3b97`。音響録音・聴取と倍率の異なる物理ディスプレイ間の移動は統合試験に引き継ぐ。[Core Audioの比較](../../local/juce-retirement-dec01/audiopath-designer-proof.34pp27/designer-playback-match.json) · [範囲WAVの比較](../../local/juce-retirement-dec01/audiopath-designer-proof.34pp27/final-range.log)

## 診断と復旧

英語1280 ptと日本語900 ptの診断PNGに、ルーティング表、Palette、確定済みの名前と枠、操作ボタンを記録した。AppKitのウィンドウ画像に文字入力欄が合成されなかったため、Reskia面に確定済みの名前を描いてAppKitの入力欄の背後に置いた。診断の文字欄はReskiaで描いた確定値を示す。編集中のIME表示は通常画面で採取した。[英語の診断PNG](../../local/juce-retirement-dec01/audiopath-designer-proof.34pp27/final-en/diagnostic.png) · [日本語の診断PNG](../../local/juce-retirement-dec01/audiopath-designer-proof.34pp27/final-ja/diagnostic.png) · [IME変換中の画面](../../local/juce-retirement-dec01/audiopath-designer-proof.34pp27/final-ja/ime-composing.png)

`PRODUCER_AUDIOPATH_DESIGNER_SURFACE_FAILURE=initial` でAppKitの状態表示を経て回復した。`resize` では2×から1×へ移る際、再作成に失敗したフレームで直前の描画を保持した。復旧後に幅変更、履歴、保存と別起動を同じ操作列で再実行した。[初回失敗ログ](../../local/juce-retirement-dec01/audiopath-designer-proof.34pp27/final-initial/runtime.log) · [倍率変更ログ](../../local/juce-retirement-dec01/audiopath-designer-proof.34pp27/final-resize/runtime.log)

署名済み候補、素材、画面、保存AUPとSGP、範囲WAVをCT2000X8へ保管した。コピーの署名、検証資料1,576ファイルと候補132ファイルのSHA-256を確認した。[保管台帳](../../local/external-storage/juce-retirement-audiopath-designer-2026-12-02.tsv)

## 次の比較基準

同じ候補で `Container ToolGraph Proof.pro` の `Velocity Order.tgp` と `Alias Arrangement` の埋め込みToolGraphをTreeから開いた。英語1280 ptの独立TGPでは名前欄は801×25 ptで、TabでAssign to Primaryへ移り、その右にAssign to AudioPathがあった。埋め込みでは名前欄は1,078×25 ptだった。独立の1×／2×と埋め込みの2×を採取し、全素材のSHA-256が採取の前後で一致した。素材はTool Propertiesの割当試験で作成した、編集済みToolを含むコピーを使った。[独立TGP](../../local/juce-retirement-dec01/toolgraph-designer-survey.sJOqXH/reference-en/root-2x.png) · [埋め込みToolGraph](../../local/juce-retirement-dec01/toolgraph-designer-survey.sJOqXH/reference-en/embedded-2x.png) · [素材のハッシュ](../../local/juce-retirement-dec01/toolgraph-designer-survey.sJOqXH/reference-en/input.sha256)
