package zlecenia;

import elementy.Akcja;
import inwestorzy.Inwestor;

public abstract class Zlecenie implements Comparable<Zlecenie> {
    // Będę używał tutaj protected dla niektórych atrybutów i metod, bo chcę bezpośrednio używać je z innych zleceń.
    // Zlecenia są w jednym pakiecie, więc nie będzie bezpośredniego sięgania do cudzych atrybutów.
    protected final boolean typ;    // typ zlecenia: true - kupno, false - sprzedaż.
    protected final Akcja akcja;
    protected final Inwestor inwestor;
    protected final Integer limitCeny;  // Górny w przypadku zlecenia kupna, dolny w przypadku zlecenia sprzedaży.

    protected int liczbaAkcji;

    public Zlecenie(boolean typ, Akcja akcja, int liczbaAkcji, int limitCeny, Inwestor inw) {
        this.typ = typ;
        this.akcja = akcja;
        this.liczbaAkcji = liczbaAkcji;
        this.limitCeny = limitCeny;
        this.inwestor = inw;
    }

    public boolean getTyp() {
        return typ;
    }

    public Akcja getAkcja() {
        return akcja;
    }

    public Inwestor getInwestor() {
        return inwestor;
    }

    public Integer getLimitCeny() {
        return limitCeny;
    }

    public int getLiczbaAkcji() {
        return liczbaAkcji;
    }

    public void setLiczbaAkcji(int liczbaAkcji) {
        this.liczbaAkcji = liczbaAkcji;
    }

    // Metoda dla sprawdzenia, czy inwestor posiada gotówkę i akcji, żeby zlecenie było zrealizowane.
    // Bo jeśli w przypadku próby realizacji zlecenia, inwestor nie posiada w portfelu niezbędnych
    // aktywów, to zlecenie jest anulowane.
    public boolean czyInwestorMożeZrealizować() {
        if (typ) { // W przypadku zlecenia zakupu inwestor musi posiadać gotówkę.
            return limitCeny * liczbaAkcji <= inwestor.getGotówka();
        } else { // W przypadku zlecenia sprzedaży inwestor musi posiadać akcji.
            return liczbaAkcji <= inwestor.getLiczbaAkcji(akcja);
        }
    }

    @Override
    public int compareTo(Zlecenie zlecenie) {
        // CompareTo żeby sortować.
        return this.getLimitCeny().compareTo(zlecenie.getLimitCeny());
    }
}
