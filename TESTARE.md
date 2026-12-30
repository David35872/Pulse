# Testare Pulse 11.0.1

## Verificări noi pentru Windows 10 și 11 x64

Acest pachet este o versiune de test nesemnată. Am verificat local logica și structura fișierelor Windows prin compilare încrucișată. Nu am rulat pe Windows instalarea, jocurile, senzorii, PresentMon și actualizarea de pe GitHub.

1. Închide versiunea veche cu Exit și copiază separat folderul %LOCALAPPDATA%\Pulse. Păstrează copia pentru revenirea la versiunea 10. Pornește Pulse.exe sau rulează dist\PulseSetup.exe și verifică scurtătura opțională pe desktop. În Help → About trebuie să apară 11.0.1.
2. Verifică fiecare magazin în Tools → Game Library. Alege executabilul real, apoi un profil. Activează Enable Automatic Game Optimization. Verifică procesul și calea în jurnal. Repetă cu OBS pornit și Smart Game Boost. Confirmă că prioritatea OBS nu scade.
3. Deschide Smart CPU Affinity. Compară selecția cu topologia din Windows. Anulează și verifică lipsa modificărilor. Testează exportul și importul unui fișier .pulse, apoi o copie trunchiată care trebuie refuzată.
4. Activează Background Optimizer cu un joc profilat, browser în fundal și Pulse Balance dezactivat. Verifică revenirea la prioritatea normală când browserul devine activ sau după ieșirea din joc. Repetă după Stop automation and restore.
5. Pe un sistem fără PresentMon instalat, deconectează internetul și pornește Pulse. Selectează jocul și alege Tools → Live FPS + stutter detection. Confirmă și revino în joc în mod borderless. Nu trebuie să apară un dialog de alegere a fișierului. Verifică actualizarea FPS, logul și oprirea la Cancel capture. Temperaturile indisponibile trebuie marcate N/A. În Tools → PresentMon 2.6.1 and licenses verifică prezența fișierelor LICENSE.txt și THIRD_PARTY.txt și suma SHA-256 din README. După Exit din tray verifică eliminarea folderului temporar din %LOCALAPPDATA%\Pulse.
6. Cu același joc și aceeași scenă, alege Benchmark selected game - Before, apoi Capture After și Results. Pentru AutoTune rulează prima captură și apoi Run next AutoTune trial de două ori. Repetă cu anulare și verifică revenirea la prioritatea de dinainte. Nu compara scene diferite. Verifică și comportamentul la închiderea jocului.
7. Activează Automatic update checks și verifică prima interogare după un minut. Refuză instalarea și verifică dacă versiunea rămâne neschimbată. La revenirea la Pulse 10 restaurează copia de siguranță cu Pulse închis.

## Regresie


Pe Windows, într-un director de test, verifică Updates → Check for updates... fără rețea, apoi cu rețea. Versiunea curentă trebuie să rămână deschisă la eroare sau anulare. Cu o versiune stabilă mai nouă publicată, confirmă, verifică repornirea, Help → About, copia .bak și păstrarea regulilor. Testele locale simulează doar comunicarea cu procesul de actualizare.

Testează un joc din Steam aflat pe alt disc și unul din Epic cu Pulse în tray. Compară Actions log cu profilul ales. Repetă după ce dezactivezi detectarea bibliotecilor, folosind un joc din afara catalogului.


1. Extrage tot ZIP-ul într-un folder nou. Închide versiunea anterioară din System Tray cu Exit. Deschide Pulse.exe din folderul principal. Pentru instalare folosește dist\PulseSetup.exe.
2. Deschide Options → Game Optimization fără să selectezi nimic. Add Custom Game from File trebuie să fie disponibil. Apasă Cancel. Nu trebuie să apară o eroare și nu trebuie salvat niciun profil.
3. Cu jocul închis, alege fișierul real al jocului, de exemplu cs2.exe. Confirmă calea, alege Performance Gaming și verifică Manage Game Profiles. Închide Pulse din tray și redeschide-l. Profilul trebuie păstrat.
4. Activează Enable Automatic Game Optimization numai dacă dorești să testezi aplicarea. Pornește jocul și verifică în Actions log rezultatul fiecărei operații. Dacă Windows refuză operația, profilul salvat nu dovedește aplicarea.
   Pentru testul detecției automate, folosește un joc recunoscut fără profil explicit, cu Automatically Detect Games activ. Verifică mesajul Performance Gaming la două lansări succesive. Dacă ai profiluri Balanced salvate, le poți converti din Switch all Balanced profiles to Performance. Verifică întâi anularea fără schimbări.
5. Selectează în listă un program propriu, apoi folosește Add Selected Process. Verifică dacă dialogul arată calea corectă și apasă No. Ascunde rândul cu filtrul de căutare sau închide programul și așteaptă actualizarea. Intrarea pentru proces trebuie să devină indisponibilă.
6. Selectează Pulse.exe sau un proces de sistem. Adăugarea din proces trebuie să rămână indisponibilă. Nu modifica procesele protejate.
7. După test, șterge doar profilurile create pentru test și readu opțiunile la valorile anterioare.

Pentru testele automate Windows deschide dist\PulseCheck.exe. Într-un terminal poți rula și dist\PulseCheck.exe --ci. Codul 0 indică reușita. Pașii 25 și 26 verifică identificarea procesului și respingerea selecțiilor expirate sau a căilor nepermise. Testele automate folosesc un proces temporar propriu. Ele nu verifică driverele sau protecția unui joc real.
