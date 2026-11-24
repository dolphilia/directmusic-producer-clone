# UIF-06-10 Pattern Track Propertiesの入口・Group・Flags

## 原版と入力

O。DirectMusic Producer 5.3.0.900の図17・18を個別に目視した。両図の浮動窓は391 × 200 px。タブはTrack Group Assignment、Flags、Pattern、Partの順。Track Group Assignmentにはグループ1のドロップダウンと単一所属の説明がある。FlagsではPlaybackが左、Controlが右で、Enable Play、Enable Control、Send Notificationsがオン。ComposeとTransitionは無効で、下端がパネル内で途切れている。[図17](../../legacy/windows/docs/analysis/original-gui/figures/pattern-style-pat-17-group-tab.jpg) · [図18](../../legacy/windows/docs/analysis/original-gui/figures/pattern-style-pat-18-flags-tab.jpg) · [観測記録](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-style.md#原版で観測した-pattern-track) · [原版資料のハッシュ](../../local/evidence/ui-fidelity/UIF-06-10/reference.sha256)

D。原版HelpのFlags対応表で、Pattern TrackのPlaybackとControlに属する項目、ComposeとTransitionの無効状態を確認した。SDKのTrack Formでグループの `trkh` と再生構成・優先度の `trkx` を確認した。原版図18ではAudition (Design) Onlyが操作可能に見えるが、今回参照した資料から保存先を確定できなかった。[原版HelpのFlags Tab](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/flagstab.htm) · [原版HelpのPattern Track Properties](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/patterntrackproperties.htm) · [Microsoft DirectMusic SDKのTrack Form](https://documentation.help/DirectMusic/trackform.htm) · [Track Configuration](https://documentation.help/DirectMusic/trackconfiguration.htm)

L。前ケースの合成Project2を各幅の入力に使った。900 pt用のコピーに限って、既存 `trkx` の未使用ビット、非ゼロ優先度、追加の4バイトを保持する試験用データを作った。[前ケースの入力](ui-fidelity-uif-06-09-2026-11-15.md#原版と入力) · [900 pt用データの作成手順](../../local/evidence/ui-fidelity/UIF-06-10/prepare-narrow.py)

## macOS Release版での表示と操作

L・I。修正前は右クリックのPropertiesがPattern子窓のPartページを開き、F11は自由入力のグループ欄を持つ共用の浮動窓を開いた。両方の入口を同じ4タブの浮動窓に接続した。既存の共通部品を使い、391 × 200 ptにタブ、単一選択のドロップダウン、左右のチェック欄を収めた。本体幅1280／900 ptの両方で配置を照合した。Macのタイトルバーを使用し、Flagsの最下部はスクロールで確認できる。Pattern／Partタブは選択内容の要約と既存の子窓の設定ページへの入口を置いた。[修正前のF11](../../local/evidence/ui-fidelity/UIF-06-10/baseline-key.jpg) · [1280 ptのGroup](../../local/evidence/ui-fidelity/UIF-06-10/wide-group.jpg) · [1280 ptのFlags](../../local/evidence/ui-fidelity/UIF-06-10/wide-flags.jpg) · [900 ptのGroup](../../local/evidence/ui-fidelity/UIF-06-10/narrow-group.jpg) · [900 ptのFlags下端](../../local/evidence/ui-fidelity/UIF-06-10/narrow-flags-scrolled.jpg)

L。Groupを開くと値にフォーカスする。1280 ptでGroup 3をハイライトしてEscで1に戻り、Returnで3を確定。Undo／Redoで1と3を往復してもPattern Track PropertiesのGroupページに留まった。FlagsではEnable Playが先にフォーカスされ、TabとSpaceでEnable Controlを解除できた。マウスでOverride Primaryをオンにし、Undo／Redoを確認した。F11で閉じてTimelineに戻り、同じ選択から再びF11で開けた。900 ptではドロップダウンをGroup 32まで進め、Enable PlayとSend Notificationsをオフ、Controlling Segment: Override Notificationをオンにした。F11の開閉を挟んでSequence Track Propertiesに切り替え、Patternに戻るとGroup 32を表示した。[操作とフォーカスの記録](../../local/evidence/ui-fidelity/UIF-06-10/accessibility.json) · [変更後のFlags](../../local/evidence/ui-fidelity/UIF-06-10/wide-flags-final.jpg)

## 保存・別起動と残項目

L。プロセスを終了して開き直すと、各幅でGroupとFlagsが復元された。SGPを独立に解析し、1280 ptの `trkh.dwGroup` が `0x00000004`、新規 `trkx` が `0x00000032`・優先度0、900 ptのGroupが `0x80000000`、`trkx` が `0x40020008` であったことを確認した。900 ptの既存ビット `0x40000000`・優先度 `0x1234`・追加データ `0x76543210` を保持した。両幅でほかの9トラック、内蔵Patternの `DMPT` 本体、Chordmap、Segment2はバイト一致。PROは対象SGPの更新時刻とサイズの欄だけが入出力で異なる可能性があり、実ファイルの値との一致を確認した。Release CTest 145件成功。[1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-06-10/wide-group-reopened.jpg) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-06-10/narrow-flags-reopened.jpg) · [独立検証](../../local/evidence/ui-fidelity/UIF-06-10/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-10/ctest-release.log)

UIF-06-10はPropertiesの入口、Group、Flagsの表示と編集・保存を受入。保存形式を確定できていないAudition (Design) Onlyは無効表示とした。個々のFlagsによる演奏結果を照合する試験と、浮動窓を開いたまま別文書へ切り替える試験は未実施。次はUIF-06-11でPatternタブとLength・Time Signature and Gridのダイアログを照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
