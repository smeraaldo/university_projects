package zlecenia;

import elementy.Akcja;
import inwestorzy.Inwestor;

public class ZlecenieNatychmiastowe extends Zlecenie {
    public ZlecenieNatychmiastowe(boolean typ, Akcja akcja, int liczbaAkcji, int limitCeny, Inwestor inw) {
        super(typ, akcja, liczbaAkcji, limitCeny, inw);
    }
}
