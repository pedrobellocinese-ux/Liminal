# Liminal: come ottenere il VST3 (Windows)

## Metodo senza installare niente (GitHub)
1. Crea un account su github.com e un nuovo repository.
2. "uploading an existing file": trascina il CONTENUTO della cartella Liminal (compresa .github), poi "Commit changes".
3. Apri la scheda Actions e aspetta la spunta verde.
4. Apri l'esecuzione e scarica "Liminal-VST3-Windows" in fondo alla pagina.

Se la scheda Actions non mostra nulla, la cartella .github non è stata caricata:
"Add file" > "Create new file", nome `.github/workflows/build.yml`, incolla il contenuto del file.

## Metodo sul tuo PC
Installa Visual Studio 2022 ("Sviluppo di applicazioni desktop con C++"), CMake e Git, poi nella cartella:

    cmake -B build -A x64
    cmake --build build --config Release

Il plugin è in build/Liminal_artefacts/Release/VST3/

## Installazione in FL Studio
1. Copia Liminal.vst3 in C:\Program Files\Common Files\VST3\
2. Options > Manage plugins > Find installed plugins
3. Aggiungi Liminal in uno slot effetto del Mixer.
