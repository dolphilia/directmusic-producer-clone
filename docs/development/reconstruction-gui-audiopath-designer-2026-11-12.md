# GUI-06B AudioPath Designerと効果の順序

この時点で残っていたBusの追加・削除は、更新したR7候補で保存・演奏まで照合した。[Bus編集の実装と再試験](reconstruction-r7-audiopath-buses-2026-11-12.md)

2026-11-12（日本時間）。原版同梱Help（D）の画面に沿って、AudioPathをMix Group／Bus／Buffer／Effects Listの表とEffect Paletteにした。表はPChannelルート順に並べ、同じMix Groupの複数Bufferは行を分ける。Sendを受けるMix-inは下に並べる。列境界と左右のペイン境界で幅を調整できる。[原版の画面と操作](../../legacy/windows/docs/analysis/original-gui/ui-08-audiopath-designer.md) · [保存したAudioPathのMac画面](../../local/evidence/gui06b-audiopath-designer/01-designer.png)

| macOS Releaseの操作 | 結果 |
| --- | --- |
| Buffer 2へWavesReverbをドラッグし、Insert New EffectでCancel | 種類と初期Instance nameを表示し、確定前の取消しで空のEffects Listを保持した |
| FileOutputをBuffer 1のSendへドロップしてFirst Takeを確定 | 選択位置の手前に入り、`First Take \| Send` となった。同じ行でFirst TakeをSendへドラッグし、`Send \| First Take` に並べ替えた |
| Send Propertiesで宛先3から4へ変更 | Cancelで3を保持し、開き直してApplyすると4へ変わった。減衰−6 dBを保持した |
| Buffer 2にSecond Takeを追加してUndo／Redo | UndoでBuffer 2の効果だけが消え、Redoで戻った。Buffer 1の効果順を保持した |
| Assign to Primary、Project保存、別プロセス起動 | SegmentのTreeからAudioPathを開き直し、両Bufferの名前と順序、Send先4を確認した。Standaloneと埋め込みの `DMAP` が一致した |

FileOutputのクラスGUIDは旧Windows版のauthoringデータを採用した。Instance nameはMacで `DSFX` 内の `UNFO/UNAM` に保存する。SDKのruntime形式は `fxhr` と任意の `data` を記述しており、名称の保存場所はMac側の推定（I）。種類が未対応の効果はPaletteで挿入を無効にし、読み込んだデータを保持する。既存の標準Buffer、Port、Route、Send、Waves Reverbの編集経路は利用できる。Busの追加・削除、複数の効果をまとめる編集、Windows固有のDSP設定は差として残る。[SDKのEffects Form](https://documentation.help/DirectMusic/documentation.pdf#page=1151) · [旧Windows版のFileOutputクラス](../../legacy/windows/src/producer/file_output_dmo.h)

同じProjectの48 kHzの範囲WAVで、PChannel 17は0〜24,000 framesの右ch、PChannel 1は24,000〜72,000 framesの左chに発音した。左chはSendの−6 dBを加えたミックス。96,000 framesの左右をDLSの元PCMから独立に計算し、最大int16誤差は0だった。Core Audio callbackでは72,000 DLS framesを生成し、2秒で自然終了した。Project、Segment、DLS、AudioPathの4ファイルは再演奏後も初回保存と全バイト一致した。[合成入力](../../local/evidence/gui06b-audiopath-designer/fixture.cpp) · [範囲WAV](../../local/evidence/gui06b-audiopath-designer/output/Mix.wav) · [独立照合](../../local/evidence/gui06b-audiopath-designer/verify.py) · [照合結果](../../local/evidence/gui06b-audiopath-designer/verified.json)

Debug／ReleaseのCTestは各141件、core ASan／UBSanは140件成功。`audio_path_document` はFileOutputの挿入位置、名称の保存、同じBufferへの重複挿入の拒否、未知データの保持を検査した。FileOutputは設定を保存できる。次に同じProjectで、各BufferのFileOutput位置から独立したWAVを収録し、既存のミックス収録と照合する。音響録音・聴取はR0-04に残る。[FileOutputのHelp図](../../legacy/windows/docs/analysis/original-gui/figures/ui13-export-help-file-output.gif) · [旧Windows版の複数Buffer検証](../../legacy/windows/docs/analysis/file-output-multi-contract.md)
