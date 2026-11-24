# 外部Styleの割り当て・Seed・再演奏

2026-11-12（日本時間）。GUI-05Eの外部Style TrackをmacOS arm64のReleaseで照合した。原版調査のQuickStartにある4/4・1拍4 Grid・112 BPMと、別ディレクトリのStyleへの参照を合成Projectで揃えた。Empty、Band／Tempoの取込み、Seedの操作は原版Helpに基づく。原版5.3.0.900でのこの操作列は調査時に接続できなかったため、根拠はD。保存と再生のMac側の規則はIとする。[原版調査とHelp図](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-style.md) · [合成入力](../../local/evidence/gui05e-style/fixture.cpp)

| Releaseの操作 | 確認結果 |
| --- | --- |
| 空のStyleセルから参照選択を開き、Cancelして保存 | Segment、Style、DLSのSHA-256が割り当て前と一致 |
| Heartland Studyを第1小節へ割り当て | Timelineに参照名、112 BPM、コピーしたBandが表示された。回帰試験では1回のUndo／Redoで3つの変更を一緒に戻せた |
| Seed Variationsを開く | EnableをオンにするとGenerate New SeedとEdit Seedが有効になった。新しい値の生成後に321を確定し、876への変更をCancelした。別起動でEnableと321を復元した |
| SegmentのBands行からBandを開く | PChannel 1の定位を左端から右端へ変更した。コピーと参照元のBandは別GUID。独立読取で定位はSegmentが127、Styleが0。コピー内のDLS参照をSegmentのディレクトリに合わせて付け替えた |
| Treeから参照元のStyleを開く | Tempoを87 BPM、First Patternの音符をGrid 0から2へ変更して保存した。SegmentとDLSのSHA-256は割り当て・定位変更後から一致し、Segmentのテンポは112 BPMだった |

4小節、48 kHz、411,429 framesのWAVを独立照合した。Seed 321での順序はFirst、First、Second、Second。Style編集前の発音開始は0、102,857、231,429、334,286 frames。編集後はFirstの2箇所が12,857と115,714 framesへ移り、Secondの2箇所は同じ時刻だった。発音は右chのみでint16値1106。編集後の別プロセス2回分のWAVは全バイト一致した。GUIの初回と別起動後の再演奏はCore Audio callbackでDLS各25,714 frames、8.571秒で自然終了した。音響録音・聴取はR0-04に残る。[独立読取](../../local/evidence/gui05e-style/verify.py) · [照合結果](../../local/evidence/gui05e-style/verified.json) · [別起動時のcallback](../../local/evidence/gui05e-style/reopened.json)

SDKの `sttr/strf`、`stmp`、`DMRF` を使い、Mac側のSeedをバージョン付き `svrd`、対応するSegment所有BandのGUIDを `sban` に保存する。割り当て位置に同じグループのBandや有効なTempoレーンの同時刻イベントがあれば既存値を使う。取り込んだBand／Tempoは独立したイベントとして編集できる。再生準備ではStyleのPatternを読み、紐付いたBandで発音する。同じ参照区間内に後置した別のBandイベントへの追従は今後の照合に残す。[DirectX SDKのStyle Track List](https://documentation.help/DirectMusic/styletracklist.htm)

有効なSeedはPattern候補の乱数と、各候補を準備するときのPart Variationに適用する。無効時は従来のMacの既定値を使う。原版のデザイン用Seedの保存バイト列、Seed無効時のシステム時計、反復ごとのPart Variation、Flagsページの照合は残る。[DirectX SDKのGUID_SeedVariations](https://documentation.help/DirectMusic/guidseedvariations.htm)

Debug／ReleaseのCTestは各139件、core ASan／UBSanは138件が成功した。回帰試験では同時刻への再割り当て、Undo／Redo、保存・再読込、Seed変更によるPattern順の差、参照元の編集が演奏に届くことを検査する。次はS4でChord／ChordMap／SignpostとCompose Chordsを照合する。[回帰試験](../../tests/segment_ref_tests.cpp) · [S4の受入](../plans/original-gui-fidelity-plan.md#styleと和声の受入手順)
