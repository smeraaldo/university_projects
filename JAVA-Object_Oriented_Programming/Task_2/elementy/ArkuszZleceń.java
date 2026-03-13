package elementy;

import inwestorzy.Inwestor;
import zlecenia.*;

import java.util.*;

public class ArkuszZleceń {
    private final Akcja akcja;
    private int nrAktTury;

    // Zlecenia zachowane jako <Numer Zlecenia, Zlecenie>.
    private final LinkedHashMap<Integer, Zlecenie> zleceniaKupna;
    private final LinkedHashMap<Integer, Zlecenie> zleceniaSprzedaży;

    public ArkuszZleceń(Akcja akcja) {
        this.akcja = akcja;

        zleceniaKupna = new LinkedHashMap<>();
        zleceniaSprzedaży = new LinkedHashMap<>();
    }

    public Akcja getAkcja() {
        return akcja;
    }

    public void dodajZlecenie(Zlecenie zlecenie) {
        // Gdy zlecenie jest typ kupno, wtedy dodajemy do zleceń kupna.
        LinkedHashMap<Integer, Zlecenie> zleceniaMap = zlecenie.getTyp() ? zleceniaKupna : zleceniaSprzedaży;

        int numerZlecenia;
        // Jeżeli pusta, numer zlecenia będzie 0.
        if (zleceniaMap.isEmpty()) {
            numerZlecenia = 0;
        } else {    // Jeżeli nie pusta, wtedy — maksymalny numer + 1.
            numerZlecenia = Collections.max(zleceniaMap.entrySet(), Map.Entry.comparingByKey()).getKey() + 1;
        }

        zleceniaMap.put(numerZlecenia, zlecenie);
    }

    public void uruchom(int nrAktTury) {
        // Jeżeli zlecenia kupna i sprzedaży są puste, nie ma co robić.
        if (zleceniaKupna.isEmpty() && zleceniaSprzedaży.isEmpty()) return;

        this.nrAktTury = nrAktTury;

        // Najpierw sortujemy zlecenia kupna malejąco oraz sprzedaży rosnąco względem limitu, bo zlecenie kupna z
        // największym limitem jest dopasowywane do zlecenia sprzedaży z najmniejszym limitem. Jeżeli są zlecenia
        // z jednakowym limitem, będzie decydowała kolejność ich zgłoszeń.
        sortujZleceniaKupna();
        sortujZleceniaSprzedaży();

        // Idziemy po wszystkich zleceniach kupna i obsługujemy ich.
        if (!zleceniaKupna.isEmpty()) {
            Iterator<Zlecenie> iteratorZK = zleceniaKupna.values().iterator();
            while (iteratorZK.hasNext()) {
                Zlecenie zl = iteratorZK.next();

                // Gdy zlecenie kupna z największym limitem jest mniej niż zlecenie sprzedaży z najmniejszym limitem,
                // nie możemy już obsłużyć zlecenie natychmiastowe i WA, oraz nie trzeba obsługiwać zlecenie bez
                // terminu, ale musimy na przyszłość wyczyść (jeżeli trzeba) zlecenie do końca okr. tury.
                // Też sprawdzamy, czy inwestory mogą realizować to zlecenie.
                boolean możemyObsłużyć;
                if (!zleceniaSprzedaży.isEmpty()) {
                    możemyObsłużyć = zl.getLimitCeny() >= zleceniaSprzedaży.sequencedValues().getFirst().getLimitCeny()
                            && zl.czyInwestorMożeZrealizować();
                } else {
                    możemyObsłużyć = false;
                }

                switch (zl) {
                    case ZlecenieBezTerminu _:
                        // Jeżeli po obsłużeniu musimy usunąć — usuwamy.
                        if (obsłużZleceniaPodstawowe(zl)) {
                            iteratorZK.remove();
                        }
                        break;

                    case ZlecenieDoKońcaOkrTury zlD:
                        // Zmienna sprawdza, czy kolejna tura będzie większa niż określona dla zlecenia.
                        boolean usuń = nrAktTury + 1 > zlD.getNrOkreślonejTury();

                        // Jeżeli po obsłużeniu musimy usunąć lub usuń == true — usuwamy.
                        if (obsłużZleceniaPodstawowe(zl) || usuń) {
                            iteratorZK.remove();
                        }
                        break;

                    case ZlecenieNatychmiastowe _:
                        if (możemyObsłużyć) {
                            obsłużZleceniaPodstawowe(zl);
                        }

                        // Zawsze usuwamy.
                        iteratorZK.remove();
                        break;

                    case ZlecenieWA _:
                        if (możemyObsłużyć) {
                            obsłużZlecenieWA(zl);
                        }

                        // Zawsze usuwamy.
                        iteratorZK.remove();
                        break;

                    default:
                        break;
                }
            }
        }

        // Musimy też obsłużyć zlecenia sprzedaży, ale już wiemy, że wszystkie zlecenia kupna, które można było
        // obsłużyć, są już obsługiwane. Więc po prostu obsłużmy zlecenia tak, jak kupna z możemyObsłużyć = false.
        if (!zleceniaSprzedaży.isEmpty()) {
            Iterator<Zlecenie> iteratorZS = zleceniaSprzedaży.values().iterator();
            while (iteratorZS.hasNext()) {
                Zlecenie zl = iteratorZS.next();

                switch (zl) {
                    case ZlecenieDoKońcaOkrTury zlD -> {
                        // Sprawdzamy, czy kolejna tura będzie większa niż określona dla zlecenia.
                        if (nrAktTury + 1 > zlD.getNrOkreślonejTury()) {
                            iteratorZS.remove();
                        }
                    }

                    case ZlecenieNatychmiastowe _, ZlecenieWA _ -> iteratorZS.remove();
                    // Nie musimy obsługiwać zlecenie bez terminu, bo gdyby było zrealizowane w całości,
                    // to go by już nie było.
                    default -> {}
                }
            }
        }
    }

    // Używamy boolean tutaj, bo chcemy wiedzieć, czy musimy usunąć zlecenie po jego obsłużeniu.
    private boolean obsłużZleceniaPodstawowe(Zlecenie zlGłówne) {
        Inwestor inwGłówny = zlGłówne.getInwestor();
        Iterator<Zlecenie> iterator = zleceniaSprzedaży.values().iterator();

        // Idziemy po wszystkich zleceniach sprzedaży.
        while (iterator.hasNext()) {
            Zlecenie zlSprzedaży = iterator.next();

            // Inwestor musi posiadać aktywy oraz zlecenie kupna musi mieć większy limit ceny niż zl. sprzedaży.
            if (zlSprzedaży.czyInwestorMożeZrealizować() && zlGłówne.getLimitCeny() >= zlSprzedaży.getLimitCeny()) {
                int lAGłówna = zlGłówne.getLiczbaAkcji();
                int lASprzedaży = zlSprzedaży.getLiczbaAkcji();
                int liczbaAkcji = Math.min(lAGłówna, lASprzedaży);
                int cenaSprzedaży = zlSprzedaży.getLimitCeny();

                obsłużInwestorów(inwGłówny, zlGłówne, zlSprzedaży, liczbaAkcji, cenaSprzedaży);
                akcja.setOstatniaCena(cenaSprzedaży, nrAktTury);

                // Obsługa zlecenia. Jeżeli główne zlecenie jest większe niż zlecenie sprzedaży, realizujemy
                // zlecenie główne częściowe, a zlecenie sprzedaży usuwamy.
                if (lAGłówna > lASprzedaży) {
                    zlGłówne.setLiczbaAkcji(lAGłówna - liczbaAkcji);
                    iterator.remove(); // Usuwamy zlecenie sprzedaży.
                } else {
                    // Jeżeli główne zlecenie jest mniejsze niż zlecenie sprzedaży, realizujemy
                    // zlecenie sprzedaży częściowe, a zlecenie główne usuwamy.
                    zlSprzedaży.setLiczbaAkcji(lASprzedaży - liczbaAkcji);

                    // Jeżeli liczba akcji kupna była równą liczbie akcji sprzedaży, usuwamy też zl. sprzedaży.
                    if (zlSprzedaży.getLiczbaAkcji() == 0) iterator.remove();

                    // Możemy dalej nie iść, bo zlecenie główne już jest realizowane.
                    return true;
                }
            }
        }

        return false;
    }

    // Wiemy, że zawsze musimy usunąć to zlecenie po obsłudzę, więc będzie void.
    private void obsłużZlecenieWA(Zlecenie zlGłówne) {
        Inwestor inwGłówny = zlGłówne.getInwestor();
        int lAGłówna = zlGłówne.getLiczbaAkcji();

        // Jeszcze nie wiemy, czy zlecenie WA można realizować w całości. Więc musimy to sprawdzić.
        boolean czyMożnaRealizować = false;
        int tempLA = 0; // Czasowa liczba akcji. Faktycznie, suma wszystkich akcji sprzedaży.
        List<Zlecenie> listaSprzedaży = new ArrayList<>();

        // Idziemy po wszystkich zleceniach sprzedaży, póki tempLA nie będzie > lAGłówna. Jeżeli nie może być większa,
        // wychodzimy z cyklu i nie można realizować zlecenie WA.
        for (Zlecenie zlSprzedaży : zleceniaSprzedaży.values()) {
            // Jeżeli limit ceny zlecenia sprzedaży jest już większe, możemy dalej nie iść (nie możemy nic kupić),
            // bo zlecenia sprzedaży są posortowane rosnąco.
            if (zlGłówne.getLimitCeny() < zlSprzedaży.getLimitCeny()) {
                break;
            }

            if (zlSprzedaży.czyInwestorMożeZrealizować()) {
                // Też tutaj musimy sprawdzić, czy to zlecenie nie jest zleceniem WA i czy nie będzie ostatnim,
                // bo gdy jest, nie możemy go wykonać i nie dodajemy do listy.
                if (!(zlSprzedaży instanceof ZlecenieWA) || tempLA + zlSprzedaży.getLiczbaAkcji() < lAGłówna) {
                    tempLA += zlSprzedaży.getLiczbaAkcji();
                    listaSprzedaży.add(zlSprzedaży);
                }
            }

            // Już możemy realizować. Sprawdziliśmy przed wchodzeniem do metody, czy zlecenie WA może być realizowane.
            if (tempLA > lAGłówna) {
                czyMożnaRealizować = true;
                break;
            }
        }

        if (czyMożnaRealizować) {
            Iterator<Zlecenie> iterator = listaSprzedaży.iterator();

            // Idziemy po wszystkich zleceniach sprzedaży z listy sprzedaży i realizujemy ich.
            while (iterator.hasNext()) {
                Zlecenie zlSprzedaży = iterator.next();
                int lASprzedaży = zlSprzedaży.getLiczbaAkcji();
                int liczbaAkcji = Math.min(lAGłówna, lASprzedaży);
                int cenaSprzedaży = zlSprzedaży.getLimitCeny();

                obsłużInwestorów(inwGłówny, zlGłówne, zlSprzedaży, liczbaAkcji, cenaSprzedaży);
                akcja.setOstatniaCena(cenaSprzedaży, nrAktTury);

                // Obsługa zlecenia.
                if (lAGłówna > lASprzedaży) {
                    zlGłówne.setLiczbaAkcji(lAGłówna - liczbaAkcji);
                    // Usuwamy zlecenie sprzedaży ze zleceń i iterator.
                    zleceniaSprzedaży.values().remove(zlSprzedaży);
                    iterator.remove();
                } else {
                    // Jeżeli główne zlecenie jest mniejsze niż zlecenie sprzedaży, realizujemy
                    // zlecenie sprzedaży częściowe, a zlecenie główne usuwamy.
                    zlSprzedaży.setLiczbaAkcji(lASprzedaży - liczbaAkcji);

                    // Jeżeli liczba akcji kupna była równą liczbie akcji sprzedaży, usuwamy też zl. sprzedaży.
                    if (zlSprzedaży.getLiczbaAkcji() == 0) {
                        iterator.remove();
                    }
                }
            }
        }
    }

    private void obsłużInwestorów(Inwestor inwGłówny, Zlecenie zlGłówne, Zlecenie zlSprzedaży, int lAkcji, int cena) {
        Inwestor inwSprzedaży = zlSprzedaży.getInwestor();

        inwGłówny.setLiczbaAkcji(akcja, inwGłówny.getLiczbaAkcji(akcja) + lAkcji);
        inwGłówny.setGotówka(zlGłówne.getInwestor().getGotówka() - (lAkcji * cena));

        inwSprzedaży.setLiczbaAkcji(akcja, inwSprzedaży.getLiczbaAkcji(akcja) - lAkcji);
        inwSprzedaży.setGotówka(zlSprzedaży.getInwestor().getGotówka() + (lAkcji * cena));
    }

    private void sortujZleceniaKupna() {
        // Sortujemy zlecenia kupna malejąco.
        List<Map.Entry<Integer, Zlecenie>> list = new ArrayList<>(zleceniaKupna.entrySet());

        list.sort(Collections.reverseOrder(Map.Entry.comparingByValue()));

        zleceniaKupna.clear();

        for (Map.Entry<Integer, Zlecenie> entry : list) {
            zleceniaKupna.put(entry.getKey(), entry.getValue());
        }
    }

    private void sortujZleceniaSprzedaży() {
        // Sortujemy zlecenia sprzedaży rosnąco.
        List<Map.Entry<Integer, Zlecenie>> list = new ArrayList<>(zleceniaSprzedaży.entrySet());
        list.sort(Map.Entry.comparingByValue());

        zleceniaSprzedaży.clear();

        for (Map.Entry<Integer, Zlecenie> entry : list) {
            zleceniaSprzedaży.put(entry.getKey(), entry.getValue());
        }
    }
}
