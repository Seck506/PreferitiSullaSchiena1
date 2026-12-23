# Preferiti sulla schiena

Mostra sulla schiena del personaggio gli oggetti dell'inventario che sono tra i preferiti e non sono equipaggiati.

| Oggetto | Posizione |
|---|---|
| Spadoni, asce e martelli a due mani | In diagonale; due formano una X |
| Scudo | Al centro della schiena |
| Arco o balestra | In orizzontale |
| Frecce o dardi | In orizzontale, all'altezza della vita |

Quando estrai un'arma, il gioco la mette in mano come sempre; quando la rinfoderi torna al suo posto sulla schiena. Se hai due spadoni, l'altro resta sulla diagonale opposta. Anche lo scudo equipaggiato va sulla schiena ad arma rinfoderata e torna al braccio quando la estrai. Se lo preferisci sempre al braccio, metti `AncheEquipaggiato = 0` nella sezione `[Scudo]` del file .ini.

Le frecce restano sempre in vita. Se ne equipaggi un tipo diverso, anche non preferito, si vede quello.

## Cosa serve per giocare

- Skyrim Special Edition o Anniversary Edition (non la versione del 2011)
- SKSE64 per la tua versione del gioco
- Address Library for SKSE Plugins

Non ci sono file .esp.

## Compilare la mod

Serve una volta sola. Scegli uno dei due modi.

### Con GitHub, senza installare niente

1. Crea un repository nuovo su github.com.
2. Scegli "uploading an existing file" e trascina tutto il contenuto di questa cartella, compresa `.github`.
3. Conferma con "Commit changes".
4. Apri la scheda "Actions" e aspetta il segno verde.
5. Apri l'esecuzione e scarica "PreferitiSullaSchiena" in fondo alla pagina.

### Sul tuo PC

1. Installa Git e Visual Studio con "Sviluppo di applicazioni desktop con C++".
2. Metti questa cartella in un percorso breve, per esempio `C:\mod`.
3. Fai doppio clic su `Compila.bat`. Alla fine trovi `PreferitiSullaSchiena.zip`.

## Installare

Installa lo zip ottenuto con Mod Organizer 2 o Vortex, poi avvia il gioco da SKSE.

## Regolare le posizioni

Apri `Data/SKSE/Plugins/PreferitiSullaSchiena.ini`. Se lo salvi mentre il gioco è aperto, le modifiche si vedono entro un secondo circa. Con Mod Organizer 2 modifica il file nella cartella della mod.

## Limiti

- Vale solo per il giocatore, non per i seguaci.
- Mostra al massimo due armi a due mani, un arco, uno scudo e un tipo di frecce.
- Spade a una mano, pugnali e bastoni non vengono mostrati.
- Gli oggetti si vedono in terza persona.
- Non usarla insieme a mod che fanno la stessa cosa, come Immersive Equipment Displays o All GUD: vedresti gli oggetti doppi.

## Se qualcosa non va

Il registro è in `Documenti/My Games/Skyrim Special Edition/SKSE/PreferitiSullaSchiena.log`.

## Licenza

Copyright (C) 2026 Seck506. La mod è rilasciata con licenza GPL-3.0 o successiva (`LICENSE.txt`), con le eccezioni in `LICENSE-EXCEPTIONS.md`, perché usa CommonLibSSE-NG. Puoi modificarla e ridistribuirla mantenendo la stessa licenza e il codice sorgente pubblico.
