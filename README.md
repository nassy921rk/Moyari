# MOYARI — anemoia guitar effects

ギター用エフェクター(VST3 / Standalone)。音はすべて計算で作っています。

音の通り道: INPUT → RUST(歪み) → TAPE(古いテープ) → SWAY(コーラス/ビブラート) → HAZE(こだま+残響) → OUTPUT

## 操作
- つまみ: 上下にドラッグ(Shift で細かく)。ホイールでも動く。ダブルクリックでプリセットの値に戻る
- 丸いボタン: その効果の ON / OFF(HAZE は OFF にしても余韻が残る)
- 上の名前: クリックで一覧、< > で前後
- IN の右の箱: MONO 1(入力1のギター) / MONO 2(入力2) / STEREO
- FADE: 全体の古び具合。0 にすると足されない
- LEARN: 割り当てたいつまみ・ボタンをクリックしてから、MIDI 機器を動かす
  - つまみは CC、ON/OFF と < > は CC かノート
  - 右クリックで解除
  - 保存先: %APPDATA%\BedroomLab\Moyari\midi-map.xml

## GitHub でのビルド(Windows)
1. GitHub で新しいリポジトリを作る
2. `Add file → Upload files` で CMakeLists.txt、README.md、Source、tests をドラッグして `Commit changes`
3. `Add file → Create new file` を押し、名前に `.github/workflows/build.yml` と打って、同じファイルの中身を貼り、`Commit changes`
4. `Actions` タブで緑のチェックが付くのを待ち、その実行ページの下の `Moyari-Windows` をダウンロード
5. `Moyari.vst3` フォルダーを `C:\Program Files\Common Files\VST3` にコピー(`Moyari.exe` は単体で起動)

## 単体(Moyari.exe)でギターを鳴らすとき
上に `Audio input is muted` と出たら `Settings...` を開き、`Mute audio input` のチェックを外す。
音が回り込む(キーンと鳴る)のを防ぐため、ヘッドホンで。Windows は ASIO を使わない作りなので、遅れが気になる場合は DAW で使う。

プラグインコード: Blab / Myri
