package testy;

import elementy.Akcja;
import inwestorzy.Inwestor;
import inwestorzy.InwestorRANDOM;
import inwestorzy.InwestorSMA;
import main.SystemTransakcyjny;
import org.junit.jupiter.api.Test;

import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;

import static org.junit.jupiter.api.Assertions.assertEquals;

public class SymulacjaTests {

    @Test
    public void testJednegoInwestora() {
        // Wyjaśnienie: ponieważ to jeden inwestor, nie powinna się zmienić liczba gotówki oraz liczba akcji,
        // bo będzie zawsze kupował akcji u siebie.

        // Robimy akcji.
        List<Akcja> akcji = new ArrayList<>();
        Akcja akcja1 = new Akcja("APL", 10);
        akcji.add(akcja1);

        // Robimy portfel.
        LinkedHashMap<Akcja, Integer> portfel = new LinkedHashMap<>();
        portfel.put(akcja1, 100);

        // Robimy inwestorów.
        List<Inwestor> inwestorzy = new ArrayList<>();
        Inwestor inw1 = new InwestorRANDOM(100, portfel);
        inwestorzy.add(inw1);

        SystemTransakcyjny sT = new SystemTransakcyjny(inwestorzy, akcji, 100);
        sT.uruchom();

        // Testujemy.
        assertEquals("100 APL:100", inw1.toString());
    }

    @Test
    public void testInwestorówSMA() {
        // Wyjaśnienie: wszystkie inwestory będą SMA inwestor, a liczba tur - 10,
        // więc nie będzie tutaj żadnych zmian w portfelach.

        // Robimy akcji.
        List<Akcja> akcji = new ArrayList<>();
        Akcja akcja1 = new Akcja("GOGLE", 10);
        akcji.add(akcja1);

        // Robimy portfel.
        LinkedHashMap<Akcja, Integer> portfel = new LinkedHashMap<>();
        portfel.put(akcja1, 100);

        // Robimy inwestorów.
        List<Inwestor> inwestorzy = new ArrayList<>();
        Inwestor inw1 = new InwestorSMA(100, portfel);
        Inwestor inw2 = new InwestorSMA(100, portfel);
        Inwestor inw3 = new InwestorSMA(100, portfel);
        inwestorzy.add(inw1);
        inwestorzy.add(inw2);
        inwestorzy.add(inw3);

        SystemTransakcyjny sT = new SystemTransakcyjny(inwestorzy, akcji, 10);
        sT.uruchom();

        // Testujemy.
        assertEquals("100 GOGLE:100", inw1.toString());
        assertEquals("100 GOGLE:100", inw2.toString());
        assertEquals("100 GOGLE:100", inw3.toString());
    }

    @Test
    public void testGotówkiIAkcji() {
        // Wyjaśnienie: gotówka i akcji muszą być stałe, czyli nie może być więcej/mniej.

        // Robimy akcji.
        List<Akcja> akcji = new ArrayList<>();
        Akcja akcja1 = new Akcja("MSS", 10);
        akcji.add(akcja1);

        // Robimy portfel.
        LinkedHashMap<Akcja, Integer> portfel = new LinkedHashMap<>();
        portfel.put(akcja1, 100);

        // Robimy inwestorów.
        List<Inwestor> inwestorzy = new ArrayList<>();
        Inwestor inw1 = new InwestorSMA(100, portfel);
        Inwestor inw2 = new InwestorSMA(100, portfel);
        inwestorzy.add(inw1);
        inwestorzy.add(inw2);

        SystemTransakcyjny sT = new SystemTransakcyjny(inwestorzy, akcji, 100);
        sT.uruchom();

        // Testujemy.
        int sumaGotówki = 0;
        int sumaAkcji = 0;

        for (Inwestor inw : inwestorzy) {
            sumaGotówki += inw.getGotówka();
            sumaAkcji += inw.getLiczbaAkcji(akcja1);
        }

        assertEquals(200, sumaGotówki);
        assertEquals(200, sumaAkcji);
    }

    @Test
    public void testBezGotówki() {
        // Wyjaśnienie: gotówka będzie 0, więc nie powinno być żadnej transakcji.

        // Robimy akcji.
        List<Akcja> akcji = new ArrayList<>();
        Akcja akcja1 = new Akcja("MSS", 10);
        akcji.add(akcja1);

        // Robimy portfel.
        LinkedHashMap<Akcja, Integer> portfel = new LinkedHashMap<>();
        portfel.put(akcja1, 100);

        // Robimy inwestorów.
        List<Inwestor> inwestorzy = new ArrayList<>();
        int gotówka = 0;
        Inwestor inw1 = new InwestorSMA(gotówka, portfel);
        Inwestor inw2 = new InwestorSMA(gotówka, portfel);
        inwestorzy.add(inw1);
        inwestorzy.add(inw2);

        SystemTransakcyjny sT = new SystemTransakcyjny(inwestorzy, akcji, 100);
        sT.uruchom();

        // Testujemy.
        int sumaGotówki = 0;
        int sumaAkcji = 0;

        for (Inwestor inw : inwestorzy) {
            sumaGotówki += inw.getGotówka();
            sumaAkcji += inw.getLiczbaAkcji(akcja1);
        }

        assertEquals("0 MSS:100", inw1.toString());
        assertEquals("0 MSS:100", inw2.toString());}

    @Test
    public void testBezAkcji() {
        // Wyjaśnienie: liczba akcji będzie 0, więc nie powinno być żadnej transakcji.

        // Robimy akcji.
        List<Akcja> akcji = new ArrayList<>();
        Akcja akcja1 = new Akcja("MSS", 10);
        akcji.add(akcja1);

        // Robimy portfel.
        LinkedHashMap<Akcja, Integer> portfel = new LinkedHashMap<>();
        portfel.put(akcja1, 0);

        // Robimy inwestorów.
        List<Inwestor> inwestorzy = new ArrayList<>();
        int gotówka = 100;
        Inwestor inw1 = new InwestorSMA(gotówka, portfel);
        Inwestor inw2 = new InwestorSMA(gotówka, portfel);
        inwestorzy.add(inw1);
        inwestorzy.add(inw2);

        SystemTransakcyjny sT = new SystemTransakcyjny(inwestorzy, akcji, 100);
        sT.uruchom();

        // Testujemy.
        int sumaGotówki = 0;
        int sumaAkcji = 0;

        for (Inwestor inw : inwestorzy) {
            sumaGotówki += inw.getGotówka();
            sumaAkcji += inw.getLiczbaAkcji(akcja1);
        }

        assertEquals("100 MSS:0", inw1.toString());
        assertEquals("100 MSS:0", inw2.toString());}

    @Test
    public void testBezTur() {
        // Robimy akcji.
        List<Akcja> akcji = new ArrayList<>();
        Akcja akcja1 = new Akcja("MSS", 10);
        akcji.add(akcja1);

        // Robimy portfel.
        LinkedHashMap<Akcja, Integer> portfel = new LinkedHashMap<>();
        portfel.put(akcja1, 0);

        // Robimy inwestorów.
        List<Inwestor> inwestorzy = new ArrayList<>();
        int gotówka = 100;
        Inwestor inw1 = new InwestorSMA(gotówka, portfel);
        Inwestor inw2 = new InwestorSMA(gotówka, portfel);
        inwestorzy.add(inw1);
        inwestorzy.add(inw2);

        SystemTransakcyjny sT = new SystemTransakcyjny(inwestorzy, akcji, 0);
        sT.uruchom();

        // Testujemy.
        int sumaGotówki = 0;
        int sumaAkcji = 0;

        for (Inwestor inw : inwestorzy) {
            sumaGotówki += inw.getGotówka();
            sumaAkcji += inw.getLiczbaAkcji(akcja1);
        }

        assertEquals("100 MSS:0", inw1.toString());
        assertEquals("100 MSS:0", inw2.toString());}
}
