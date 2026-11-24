# AudioPathのバス編集と配布候補の再試験

2026-11-12（日本時間）。AudioPath DesignerのBus列とBuffer列の右クリックから `Add/Remove Buses` を開く。Busセルのダブルクリックと、表にフォーカスがあるときのReturnにも対応する。左に利用可能なバス、右に使用中のバスを置き、Add、Remove、Reset、OK、Cancelを用意した。使用中が2バスに達すると追加が無効になる。原版の画面は同梱Help（D）に基づく。Macでは1つのBufferを編集し、OKとCancelは下部に置いた。[原版の操作とHelp画像](../../legacy/windows/docs/analysis/original-gui/ui-08-audiopath-designer.md)

## 保存と演奏

Mono、Stereo (L+R)、Left、Rightを扱う。Monoは左右を平均して両側に出し、2チャンネルのLeft／Right単独指定ではその側だけを入力する。左右を逆順で指定した場合は入力を交換する。これらの音声処理とResetの初期値はMac側の仕様（I）。Resetは元のチャンネル数に対応するMonoかStereoに戻す。PChannelの接続を外す場合はRouteを編集する。Reverb SendとChorus Sendはシンセのバスとして一覧に表示し、追加を無効にした。読み込んだこれらのIDや未知のIDはRIFFに保持し、再生では既存のmono／stereo近似を使う。BufferのEffects Listに挿入するSendとWaves Reverbは引き続き実行する。[SDKのBuffer形式](https://documentation.help/DirectMusic/directsoundbufferconfigurationform.htm) · [Microsoftのバス識別子](https://microsoft.github.io/windows-docs-rs/doc/windows/Win32/Media/Audio/DirectMusic/index.html#constants)

独立したAudioPathとSegment内のAudioPathを同じ処理で編集する。確定時に `DSBC/bsid` と必要な場合は `dsbd` のチャンネル数を更新する。標準Mono／Stereoに実際の変更があればUser Definedに変換し、PChannelルートも新しいBuffer GUIDへ更新する。Cancelと無変更の確定は履歴や保存内容を変更しない。Mix-inはEffects ListのSendを受ける。3-Dとその他の標準Bufferは既存設定を保持する。[AudioPathの設計](../architecture/producer-reconstruction-spec.md#audiopath)

## 配布ZIPから展開した候補での照合

固定JUCEからarm64 Releaseを新規構成し、ad-hoc署名と展開後の実行ファイルを照合した。MacBook Pro（Apple M1 Pro、macOS 15.6.1）で検証した。以前の配布候補とその検証記録を保持し、今回の変更が関わる再試験を新しい候補に結んだ。[更新したZIP](../../build/r7-buses-distribution/DirectMusic%20Producer%20macOS%20arm64.zip) · [候補のSHA-256](../../local/evidence/r7-audiopath-buses/candidate.sha256) · [ソースのSHA-256](../../local/evidence/r7-audiopath-buses/source.sha256) · [署名](../../local/evidence/r7-audiopath-buses/signature.log)

| 操作 | 結果 |
| --- | --- |
| Busセルをダブルクリックし、LeftをRemoveしてCancel | AudioPathの未保存表示は付かなかった |
| 右クリックメニューから開き直し、Remove、Reset、対応外バスを選択 | ResetでLeftとRightに戻った。2バスが使用中のときとReverb Sendを選んだときはAddが無効だった |
| Rightだけを確定し、Undo／Redo | UndoでLeftとRightに戻り、RedoでRightだけを復元した |
| Assign to Primary、Save Project、終了・別起動 | 保存した `bsid` は1、チャンネル数は2、PChannel 1〜16を保持した。Standaloneと埋め込みのDMAPが一致した。未知chunk、音符を含むSegmentの他のchunkとDLSのバイトを保持した |
| 別起動で再演奏・範囲WAV | 48 kHz／256 framesのCore AudioでDLS 48,000 framesを生成し、2.000秒で自然停止した。96,000 framesのWAVは左が全て無音、右が編集前と全sample一致した |

従来のStereo、S5、S6、Sendを含む全区間のWAVは各96,000 frames、残響の部分範囲は14,000 framesで、基準と全バイト一致した。自動試験はDebug／Release各143件、core ASan／UBSan 142件成功。既存の `audio_path_document` に標準Bufferの変換とGUID、無変更の確定、不正な入力、Monoと左右の出力の検査を追加した。音響録音・聴取と物理MIDIは未検証。[独立したRIFF・PCM照合](../../local/evidence/r7-audiopath-buses/verified.json) · [Core Audio診断](../../local/evidence/r7-audiopath-buses/reopened.json) · [Release CTest](../../local/evidence/r7-audiopath-buses/ctest-release.log)
