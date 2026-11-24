# R7のS4 StylePlayerと別起動後のMotif再生

2026-11-12（日本時間）。最初の統合候補でStylePlayerを開くと、標準サイズの本体でもSeed欄に下端のボタンが重なった。原版StylePlayerのリソースでは生成設定と試聴操作がまとまっている。Mac版ではSegment Nameを全幅にし、Style・ChordMap・Bandなどの生成設定とMotif指定を2列に並べた。Seedの表示名をアクセシビリティにも渡し、Tabは行ごとの順にした。組み合わせたMotifの試聴は既存のMotifエディターから行う。[原版のリソース](../../legacy/windows/docs/analysis/original-gui/ui-14-companion-apps.md#styleplayer) · [S4の先行照合](reconstruction-gui-s4-2026-11-12.md) · [画面の実装](../../apps/desktop/src/editors/StylePlayerDialog.cpp)

| Releaseでの操作 | 照合した結果 |
| --- | --- |
| 本体を最小の900×580 ptに縮め、生成済みのSegmentからStylePlayerを開く | 13項目とRecompose、Recompose & Play、Cancelが表示された。Segment NameからTabでSeedへ移り、483を入力してEsc。開き直すと321に戻った |
| Seed 322を入力してRecompose、Save File | RIFFの生成設定に322が入り、12小節・Rising・Variation 2と他の設定を保持した。1回のUndoで321に戻り、同じ設定で再生成したSegmentは元と全バイト一致した |
| 別プロセスを設定ファイルだけで起動 | Projectを復元し、StylePlayerにSeed 321・Chordmap1・External・12小節・Variation 2が戻った。Cancelと、SeedにフォーカスしたままReturnでのRecompose & Playを確認した。再生成後の保存も元のSegmentと全バイト一致した |
| 復元したArrangementを先頭から再生し、accordionをSaved Boundaryで重ねて個別停止 | 48 kHz／256 framesのCore Audioで、MotifはPrimary開始1秒後のBeatで発音した。右chの8音・24,000 framesを収録した。個別停止後も左chのPrimaryが続き、24秒で自然終了した。左chの先頭960,000 framesは以前のS4収録と一致した |

作業前後で子文書6件は全バイト一致した。Projectでは生成済みSegmentのファイル更新時刻だけが変わり、参照とGUIDを保持した。新しい候補のDebug／ReleaseのCTestは各143件成功。S2のStage、S3のBandとWave、S4の内蔵Pattern・外部Styleの範囲WAVも、修正前の該当ファイルと全バイト一致した。音声の確認はCore Audio callbackと演奏ミックスのWAV。次は同じRelease候補でS5・S6を照合する。[Release候補のSHA-256](../../local/evidence/r7-style-layout/candidate.sha256) · [保存とPCMの独立照合](../../local/evidence/r7-style-layout/verified.json) · [WAV回帰のSHA-256](../../local/evidence/r7-style-layout/regression/verified.sha256)
