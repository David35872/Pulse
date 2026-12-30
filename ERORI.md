# Pulse 11.0.1 — erori și soluții

## FPS indisponibil sau captură incompletă

Verifică dacă ai selectat procesul jocului, dacă Windows permite pornirea sesiunii de monitorizare și dacă jocul a produs cadre pe întreaga durată. PresentMon 2.6.1 este inclus în Pulse. Codul 6 indică faptul că sesiunea de monitorizare nu a putut porni. Verifică permisiunile și celelalte sesiuni active. Dacă verificarea de integritate eșuează, reinstalează Pulse dintr-o sursă de încredere. Ferestrele minimizate și mai multe fluxuri grafice pot invalida comparația. Încearcă aceeași scenă în mod borderless. Un rezultat absent nu înseamnă zero FPS.

## Preset incomplete

O setare a fost refuzată sau nu a putut fi confirmată. Verifică rezultatele restaurării în Actions log. Alege Custom și lasă setarea incompatibilă pe Unchanged. Dacă restaurarea automată eșuează, verifică valorile Current înainte să continui.

## Profil incompatibil

Măștile de procesor depind de topologie. Reconfigurează Smart CPU Affinity pe calculatorul țintă. Folosește un nume nou la fiecare export.


Dacă verificarea eșuează, verifică accesul la GitHub și disponibilitatea Windows PowerShell 5.1. O versiune egală sau mai veche nu se instalează. Un ZIP singur nu este suficient pentru actualizare. Pentru o înlocuire eșuată verifică directorul aplicației și copia .bak.

Pentru jocuri fără profil verifică cele trei opțiuni din README, fereastra vizibilă, excluderile și Actions log. Poți alege manual executabilul din Add Custom Game from File.


## Mesajul „Select a running game first [0x00000005] Access is denied”

În 10.0.0, meniul accepta o selecție rămasă în memorie și afișa același îndemn pentru mai multe motive de refuz. Începând cu 10.0.1, Pulse verifică rândul din lista curentă, PID-ul, momentul pornirii și calea înainte de folosirea selecției.

- Dacă jocul este închis sau rândul lipsește, folosește Options → Game Optimization → Add Custom Game from File. Selectează executabilul real, apoi Balanced Gaming, Performance Gaming sau Custom Profile.
- Dacă apare Read-only, procesul nu poate fi verificat cu permisiunile curente. Dacă apare Selected program is excluded, verifică dacă ai selectat un launcher sau o componentă de sistem.
- Dacă jocul se închide cât timp meniul este deschis, Pulse oferă alegerea fișierului. Cancel sau No nu salvează nimic.
- Dacă profilul este salvat, dar nu vezi schimbări, verifică Enable Automatic Game Optimization și eventualele reguli Current sau Always. Automatic este util numai pentru jocurile recunoscute de catalog cu detecția activă.

## Refuzuri reale

Windows poate refuza accesul la procese protejate sau din alt cont. Un profil salvat nu oferă acces suplimentar. Pulse păstrează verificările înaintea modificărilor și afișează rezultatele în Actions log. Nu dezactiva protecțiile sistemului sau ale jocului.

0xC0000061 la I/O Priority indică lipsa unui privilegiu cerut de Windows. Alege o prioritate acceptată sau lasă valoarea implicită.

## Actualizare

Folosește Exit din tray înainte de înlocuirea fișierelor. Extrage într-un folder nou. Dacă verificarea SHA-256 nu corespunde, oprește-te și descarcă din nou arhiva oficială. Vezi TESTARE.md pentru verificarea instalării și a profilurilor.
