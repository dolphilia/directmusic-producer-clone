# R4：Band編集と所有文書（2026-11-11）

後続：[DLS実装記録](reconstruction-r4-dls-2026-11-11.md)。以下の件数・保存物・未完了範囲はBand実装時点の記録。

状態：Bandの基本編集・Segment所有・履歴・保存・再読込・pan／volumeの発音経路を接続した。**R4は実装中**。DLS割当、Instrument／Region／Wave editor、基本envelope、Wave配置・書出し、Style所有は未完了。Program番号の変更を内蔵GM音色の再現とは扱わない。

前段は[Core MIDI記録](reconstruction-r3-core-midi-2026-11-11.md)、段階と受入条件は[先行再構築計画](../plans/directmusic-producer-macos-reconstruction-plan.md)。

## 根拠と実装

原版についての保存済み観測[Sequence比較](../../legacy/windows/docs/analysis/ui-sequence-original-2026-11-10.md)には、Band子窓のSegment所有者を含むタイトル、16個のPChannel、同じpan／volumeのmarkerの重なりが記されている（O）。旧[Band実装](../../legacy/windows/src/producer/band.cpp)は`bins`、`bdih`／`bd2h`等の静的な読書きを確認するLとして使い、Windowsの型やCOMを新コードへinclude・linkしていない。

`modules/formats/band.h`／`band.cpp`でBandの型付き投影と既知fieldの更新を行う。Program／bank、PChannel、各settingの有効flag、pan／volume、key bitmaskと未解釈のcollection descriptorを保持する。未知chunk、padding、`bins`のassign patch・priority・transpose・record拡張等を無関係な編集で消さない。重複PChannel、曖昧なheader、古いindexへの編集は拒否する。元の`bdih`でlogical＝physicalなら形式を維持し、両時刻を分ける明示操作時に`bd2h`へ拡張する。

新規Bandは16個のPChannelを持ち、Program／Bank／Pan／Volumeは無効、格納pan 64／volume 100から開始する。実際に値を変更すると該当flagを有効にする。Programの画面表示は1〜128、保存とMIDIは0〜127。原版の細かな見た目・全flag・全property pageが完成したとの意味ではない。

`BandEditor`は独立BandとSegment内のBandの両方に対応する。後者は所有SegmentとBandのaddressを保持し、タイトルを`Band: <Segment> - <Band>`にする。編集は所有文書のcommand・履歴へ届く。Bandの削除・置換で古いaddressのidentityが変わった場合は操作を無効にし、別のBandを黙って編集しない。

共通の`DocumentEditor`は文書所有と更新通知だけを扱い、TimelineとBandのComponentを分けた。Band窓を閉じても所有文書は保持する。TreeにはSegment内のBandを子として出し、値変更で展開・選択が失われないようsession内の安定したkeyで状態を復元する。PChannelリストのアクセシビリティ名にも番号とProgramを出す。

## 操作

- New FilesのBandで独立文書を作る。Project TreeのBand、またはTimelineのBands stripのdouble-clickで内部窓を開く。
- PChannelを選び、Propertiesで名前・Program／bank・pan／volume・適用flag、所有eventのlogical／physical tickを編集する。Enterで確定、Escapeで未確定値を戻す。
- グラフのmarkerをdragするとPan／Volumeを1つのUndo単位で変更する。同じ値のmarkerは重ね、リストから対象を選べる。Add PChannel／Removeで行を追加・削除する。
- 独立BandのInsert in Primaryはcursorに所有コピーを作り、別GUIDを付ける。後から元文書を変更しても配置済みコピーへ連動させない。共有を装った別々の正本を作らない。
- 同じphysical tickに複数Bandがある場合、stripでは最後の名前と件数をまとめて表示する。個別の所有BandはTreeから開く。この表示整理とMacの編集配置はIであり、保存event順を並べ替えない。

## 発音

Bandの有効なbank／program／pan／volumeをsample時刻へ変換し、Sequenceと同じRendererへ渡す。初期設定は同時刻のSequence controlより前に適用し、後のSequenceイベントを上書きしない。Portの異なるPChannelを同じ内部channelへ潰さない。seek／loopの基本chaseにもこの設定を使う。

pan／volumeは内蔵合成音と外部MIDIへ反映する。program／bankは外部MIDIの選択と状態保持へつながるが、現在の内蔵音は合成音が基本であり、DLS参照の解決・音源割当は次の作業。key range、transpose、priority、全articulationの実行はまだつながっていない。保持できることを演奏できることと同一視しない。

## 検査と保存物

Debug／ReleaseのCTestは各**39件**、JUCEなしASan＋UBSanは**38件**。追加した3件は次を検査する。

| ケース | 検査範囲 |
| --- | --- |
| band_edit | 16 inactive defaults、opaque header／chunk／paddingの保持、拒否された重複PChannelで元文書不変、Undo／Redo、切断されたheader・重複chunkの拒否 |
| band_ownership | 所有address、複数event、logical／physical、追加・削除で隣のBand不変、旧headerの無変更保持と必要時の拡張、誤trackの拒否 |
| band_render | 独立PChannelのpan／volume、同時刻のSequence muteを初期Bandが上書きしないこと |

通常GUIではBand Hostの所有BandでProgram 42、Pan 10、Volume 90を編集し、Volumeを1回Undo／Redo。窓を閉じ、音高60、velocity 96、開始192・duration 192の音符を作り、Projectを保存した。独立BandはProgram 54でPrimaryへ配置し、その後元のProgramだけ55へ変更して保存した。

production codecを使わないPythonのRIFF検査で、所有Bandの保存patch 41／pan 10／volume 90、配置コピーpatch 53、元文書patch 54、各16 instruments、3つの異なるGUIDを確認。`local/evidence/r4-band/gui/independent-band-audit.json`にSHA-256と値を記録した。新しい入力は自作で、legacyの原本を変更していない。

別Debugプロセスで再読込し、Band子窓と各値を確認。markerのdragでpan 25／volume 99へ変わり、1回のUndoで10／90へ復元した。Treeの子階層を維持した。PChannel 17の追加も確認してUndoし、保存済みのclean状態で正常終了した。

Releaseの再読込ではCore Audio 48 kHzで265 callbacks／135,680 frames、非ゼロframeが6,718→13,436、peak 0.0716416、両Stop後peak 0、errorなし。`reopened-audio-release.json`と`reopened-release.png`に記録した。音響録音やGM音色比較ではない。

初回の診断では停止位置から再開したため短い音符を過ぎ、2回目の発音を検査できなかった。`before-replay-start-fix.json`を保持し、再演奏診断だけを保存済みStartから開始するよう修正して同じProjectを再検査した。通常のcursor再生は変更していない。

## 次の作業

R4のDLS参照・Instrument／Region／Wave、音源割当・基本envelope・loop・trim・音声書出しへ進む。Style所有はR5と接続する。R2の残る操作回帰、R3のsecondary／Transition、R0の実音確認、R5〜R7も継続対象である。
