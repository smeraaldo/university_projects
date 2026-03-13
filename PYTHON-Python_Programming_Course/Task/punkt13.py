# Stworzyć symulator, który generuje testową bazę 20000 leków. Wartości generowanych
# 19900 leków w kolumnie “DrugBank Id” powinny mieć kolejne numery, a w pozostałych
# kolumnach wartości wylosowane spośród wartości istniejących 100 leków. 
# Zapisz wyniki w pliku drugbank_partial_and_generated.xml. 
# Przeprowadź analizę według punktów 1-12 testowej bazy.

import xml.etree.ElementTree as ET
from xml.dom import minidom
import random

namespace = {'db': 'http://www.drugbank.ca'}
file_path = 'data/drugbank_partial.xml'
output_path = 'data/drugbank_partial_and_generated.xml'

# Ładowanie bazy danych XML.
def set_drugs():
    tree = ET.parse(file_path)
    root = tree.getroot()

    # Przestrzeń nazw.
    ET.register_namespace('', "http://www.drugbank.ca")

    # Wyszukiwanie wszystkich leków.
    drugs = root.findall('db:drug', namespace)
    return [drugs, root]

# Funkcja do losowego wybierania atrybutów z różnych leków.
def create_new_drug(id, drugs):
    if not isinstance(id, int) or id < 0:
        raise TypeError(f"Invalid id: {id}. Expected a non-negative integer.")

    # Tworzenie nowego elementu głównego <drug>.
    new_drug = ET.Element('drug', attrib={'type': 'biotech', 'created': '2025-01-01', 'updated': '2025-01-01'})
    
    # Ustawienie stałego ID leku.
    ET.SubElement(new_drug, 'drugbank-id', attrib={'primary': 'true'}).text = f"DB{str(id).zfill(5)}"
    
    # Wybieranie losowej nazwy leku.
    if len(drugs) > 0:
        chosen_drug = random.choice(drugs)
    else:
        return new_drug
    
    drug_name = chosen_drug.find('db:name', namespace)
    
    if drug_name is not None:
        ET.SubElement(new_drug, 'name').text = drug_name.text
    
    # Wybieranie losowego opisu leku.
    description = chosen_drug.find('db:description', namespace)
    if description is not None:
        ET.SubElement(new_drug, 'description').text = description.text
    
    # Dodanie pozostałych tagów.
    for section in drugs[0]:  # Używamy pierwszego leku jako wzór struktury.
        if section.tag.endswith('drugbank-id') or section.tag.endswith('name') or section.tag.endswith('description'):
            continue  # Pomijamy ID, nazwę i opis, które zostały już dodane.

        # Wybieramy losowy element z wszystkich leków.
        chosen_section = random.choice(drugs).find(f'db:{section.tag.split("}")[1]}', namespace)
        if chosen_section is not None:
            new_section = ET.SubElement(new_drug, section.tag.split('}')[1])
            new_section.text = chosen_section.text

            for attr, value in chosen_section.attrib.items():
                new_section.set(attr, value)
            for child in chosen_section:
                new_section.append(child)

    return new_drug

# Zapis z formatowaniem za pomocą minidom.
def save_tree_to_file(element, file_path):
    tree = ET.ElementTree(element)
    tree.write(file_path, encoding='utf-8', xml_declaration=True, method="xml")
    
    # Otwieramy zapisany plik i formatujemy go przy pomocy minidom.
    with open(file_path, 'r', encoding='utf-8') as file:
        xml_str = file.read()
    
    # Formatowanie XML.
    reparsed = minidom.parseString(xml_str)
    pretty_xml = reparsed.toprettyxml(indent="  ")
    
    # Usuwanie zbędnych pustych linii.
    pretty_xml = "\n".join([line for line in pretty_xml.splitlines() if line.strip()])
    
    with open(file_path, 'w', encoding='utf-8') as file:
        file.write(pretty_xml)

if __name__ == "__main__":
    drugs, root = set_drugs()

    # Tworzenie nowych leków.
    for i in range(108, 1009):
        new_drug = create_new_drug(i, drugs)
        root.append(new_drug)

    save_tree_to_file(root, output_path)