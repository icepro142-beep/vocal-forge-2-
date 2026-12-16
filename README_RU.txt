MUSIC VOCAL FORGE v0.1 — VST3-плагин для FL Studio (Windows)

КАК ПОЛУЧИТЬ ПЛАГИН (без установки компиляторов)
1. Зарегистрируйтесь на github.com (бесплатно) и нажмите New repository (имя любое, например vocal-forge).
2. На странице репозитория нажмите «uploading an existing file» и перетащите в окно ВСЕ файлы и папки из этого архива
   (включая папку .github — она нужна для сборки; если папка не перетаскивается, создайте файл
   .github/workflows/build.yml через Add file → Create new file и вставьте его содержимое). Нажмите Commit changes.
3. Откройте вкладку Actions. Сборка стартует сама, занимает 10–15 минут. Дождитесь зелёной галочки.
4. Откройте завершённую сборку, внизу в разделе Artifacts скачайте MUSIC-Vocal-Forge-Installer
   (внутри MUSIC-Vocal-Forge-Setup.exe). Если установщика нет, скачайте MUSIC-Vocal-Forge-VST3-folder
   и скопируйте папку «MUSIC Vocal Forge.vst3» в C:\Program Files\Common Files\VST3
5. FL Studio: Options → Manage plugins → Find installed plugins (Start scan). Плагин появится в списке (Fx).
   Вставляйте его на дорожку вокала в микшере.

ТРЕБОВАНИЯ: FL Studio с поддержкой VST3 (рекомендуется 20.8 и новее; обновления FL бесплатные).
