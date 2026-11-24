# R4：DLS編集・音源割当・試聴（2026-11-11）

追記：以下はDLS基本編集を接続した時点の記録。その後のPCM trim／scale・Region管理は[後続記録](reconstruction-r4-pcm-2026-11-11.md)を参照。以下の件数・hash・未完了項目は当時の範囲として保持する。

状態：DLS Collectionの新規作成、Wave追加／import、Instrument追加、Region・sample／loop・基本envelopeの編集、Bandへの割当、保存・再読込・PCM発音を接続した。**R4は継続中**。既存PCMのtrim／scale・Wave文書／配置／書出し、Band key range／transpose、MIDI input monitorのDLS追従、Region追加・削除等の残る編集操作、全articulationは未完了。R5〜R7も未完了である。

前段は[Band記録](reconstruction-r4-band-2026-11-11.md)、正本は[先行再構築計画](../plans/directmusic-producer-macos-reconstruction-plan.md)。legacyの原本は変更していない。

## 参照と近似

- [旧DLS codec](../../legacy/windows/src/producer/dls.cpp)と[単位処理](../../legacy/windows/src/producer/articulation_units.h)をLとして読み、pool cue、`insh`／`rgnh`／`wlnk`、`wsmp`、connection recordの境界と保持規則を移した。Windows型・COM・旧ライブラリへの依存は追加していない。
- [MIDI AssociationのDLS Level 1入口](https://midi.org/dls-level-1)と[MicrosoftのDLS download説明](https://learn.microsoft.com/en-us/windows-hardware/drivers/audio/dls-download-support)を確認した。公開入口の存在を、仕様全文や全適合試験を確認した証拠にはしない。
- [Microsoftの単位説明](https://learn.microsoft.com/sv-se/previous-versions/ms808219%28v%3Dmsdn.10%29)を参照し、timecents・attenuationとUIの秒／dBを分離する。現在の音量envelopeはstatic EG1のAttack／Decay／Sustain／Releaseを線形に演算するIであり、原版の曲線・全modulationの一致ではない。
- [Regionの説明](https://learn.microsoft.com/nl-nl/previous-versions/ms808241%28v%3Dmsdn.10%29)を参照し、key groupと同音の排他を接続した。排他で旧voiceを最大15 msで解放する挙動、loop type 1でkey release後にloopを抜ける挙動、Macの編集配置はI。原版での新しい動的確認を実施したとの意味ではない。

## 保存モデルと編集

`dls_edit.h`／`dls_edit.cpp`はRIFFを編集する関数であり、別の可変モデルを正本にしない。Documentのcommandがコピー上で更新し、失敗時は元文書と履歴を保持する。

Wave poolが伸縮しても既存cue indexを変更せず、`ptbl`のoffsetを再計算する。RegionのlogicalなWave indexとcue indexを区別し、alias cueも読む。loop編集は`wsmp`のheader拡張、loop record拡張、tailを保持する。Regionにsample overrideがない場合、音域のみの変更でoverrideを製造しない。Inherit Waveは明示override全体を取り除き、Waveのtuning／attenuation／loopを再び使う。

Instrument／Regionの数とnative header、pool境界、key／velocity範囲、PCM alignment、loop boundsを検査する。基本PCMは8／16-bit integerで、現在の内部DLSサンプラーはmono投影。stereo／multichannelは既存のdecode経路で平均し、stereo placement、圧縮PCM、DLS Level 2条件、全modulation等の再現は未完了。未解釈データを保存から捨てない。

新規の表示名はUnicodeの`UNFO/UNAM`へ置く。ASCII名は`INFO/INAM`も更新する。既存の非ASCII INFOのcodepageを推測して一括変換せず保持する。この補助metadataを原版でのUnicode相互編集保証とは呼ばない。

## 画面と再生経路

New FilesのDLS Collectionから作成する。DLS窓はInstrument／Region／Waveの選択、Instrument・Region・Sample / Loop・Envelopeのページ、波形と鍵盤音域を持つ。Enterで現在ページを1つのcommandとして確定、Escapeで未確定値を戻す。Add Toneは自作の440 Hz PCM、Import Waveは元ファイルを変更せずpoolへ追加する。現在のAdd Instrumentは選択Waveを使う全音域のRegionを作り、その後で音域・velocityを編集する。

BandのAssign DLSからProject内のInstrumentを選ぶと、collectionのGUIDとbank／programを1つのcommandで設定する。単純な文書名一致で別collectionへすり替えない。再割当でもdescriptorの未知chunk・header拡張・paddingを保持し、古いfilenameは非activeのまま残す。Programのみの編集で同じ表示名のmetadataを書き直さない。複数の同一GUID、解決できない参照、異なるidentityはエラーとする。filename参照は所有文書の場所を基準に解決し、原本の参照値を書き換えない。

`DlsPlayback`はBandの時刻順にPChannelの割当を作り、同じPChannelでも時刻の異なるcollectionを区間として保持する。bank／program、key／velocityに合うRegionを選び、重なるRegionはlayer化する。明示DLS割当で該当patch／Regionがない場合、別のsine音へ黙って代替しない。未対応のmodulationは保持し、状態欄とtooltipに近似範囲を示す。GM音源の同梱や原版音色の一致は行っていない。

PCMはRegion・PChannel間で不変bufferを共有し、音声threadで所有権を変更しない。envelopeのframe ageをcheckpointへ含め、seekで位相とenvelopeを復元する。各score rendererは64 voices、MIDI monitorは独立64 voices。試聴は同じCore Audio callback内の別Rendererで混ぜ、Primary・cursor・MIDI出力を差し替えない。試聴用Rendererは最大64 voicesを持つ。Stop／Panicは試聴にも届く。

## 検査

Debug／ReleaseのCTestは各**45件成功**、JUCEなしASan＋UBSanは**44件成功**。TSanの`transport_publication`も成功。共有PCMを音声threadとして指定した経路で実際に読ませ、プラン更新・retirement・MIDI sinkを含むnew／delete 0を確認する。JUCE・driver全体のTSan検査とはしない。

| 追加ケース | 確認 |
| --- | --- |
| dls_edit | Instrument／Regionの所有、数、Unicode、range編集でsample継承を保つこと、Undo／Redo、範囲不正のrollback |
| dls_pool | pool offsetの再計算、cue不変、隣のPCM保持、WSMP header拡張／tail保持、loop追加・除去、sample継承復帰 |
| dls_envelope | 16.16単位、static EG1、Instrument→Regionの反映、無関係なmodulation・header・tail保持、再保存でblockが増殖しないこと |
| dls_playback | bank／program、時間付きcollection切替、独立PChannel、共有PCM、missing collection拒否、未対応patchでsineへ化けないこと |
| dls_sampler | 複数Region layer、ADSRのframe位置、release後の無音、seekのenvelope復元、key groupの排他 |
| dls_pitch | 自作A4 PCMをroot 69→MIDI 60へ再生し261.626 Hz、fine tune +100 centsで277.183 Hz（各0.05 Hz以内）をzero crossingで検査 |

## GUI、独立解析、実Core Audio

自作のBand Projectを`local/evidence/r4-dls/gui/`へコピーして実施した。

1. Mac Toneを新規作成しAdd Tone→Add Instrument。Program表示42、Region keys 48〜84／velocity 20〜127、loop start 120／length 3,600 framesを編集。
2. Region envelopeをAttack 0.01 s／Decay 0.05 s／Sustain 50%／Release 0.08 sへ編集。Audition状態を確認し、1回のUndo／Redoで4値がまとまって戻ることを確認。
3. Band Host内の最後の所有BandへAssign DLSし、Program 42とApply Bankを確認してProject保存。別の起動で音高60の音符をduration 1,536へ延長し、発音中に停止できる入力として保存。
4. production codecを使わないPython `struct`解析で保存物を監査。48 kHz／4,800 frames・約440 HzのPCM、Waveのroot key 69・loop 0〜4,800、Regionのloop 120〜3,720、音域・velocity・EG1値、cue境界、BandのGUID参照とcollection `dlid`の一致、開始192・duration 1,536・PChannel 1の音符を確認した。

`audit.py`／`independent-dls-audit.json`に解析手順と各ファイルのSHA-256を残した。既存のBand milestoneの保存物は上書きしていない。

別ReleaseプロセスでProjectからBand経由の発音を行い、さらにMac Tone単体を開いて独立試聴Rendererを検査した。`--require-dls`／`--dls-audition-probe`ではPCMを読んだframe数も必須とし、非ゼロ出力だけをsample再生の証拠にしない。

| 実callback検査 | Band経由の再演奏 | 独立したDLS試聴 |
| --- | --- | --- |
| 結果 | 成功 | 成功 |
| rate／callbacks | 48 kHz／240 | 48 kHz／255 |
| 非ゼロframes（1回目→合計） | 22,925→49,432 | 31,945→64,398 |
| PCM read frames（1回目→合計） | 22,928→49,440 | 32,000→64,512 |
| 両Stop後peak | 0 | 0 |
| error | なし | なし |

`sampled-audio-release.json`／`audition-audio-release.json`、再読込画像を保存した。初回の画像で、親LookAndFeelへ接続する前の文字色がTextEditorの内容に残り、白地で値が見えない問題を検出した。文字色を明示して初期表示を修正し、再読込画像を確認し直した。修正前画像も保持する。Core Audio callbackへ渡した出力の検査であり、音響録音・system loopback・原版との音色比較ではない。

現候補の10秒回帰負荷は48 kHz／256 frames、8 Sequence tracks／64 sine voices、1,876 callbacks、480,256 frames、4 edits、1 loop、callback処理超過0、最大0.330 msで成功した。`performance-10s-release.json`に記録。これは新しいDLS実装後の短い回帰で、以前の10分候補の記録やR7最終負荷を置き換えない。

## 続く作業

Wave文書のPCM編集・trim／loop／配置／音声書出しへ進む。DLSのRegion追加・削除、残るproperty／PCM操作、Band key range／transpose、MIDI input monitorの音源追従も残る。R2 UI回帰、R3 secondary／Transition、R0実音、R5〜R7を保持し、今回の試験を全計画の完了へ読み替えない。
