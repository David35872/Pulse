# Testare Pulse 10.1.0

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
