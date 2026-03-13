# Testy jednostkowe z pomocą biblioteki pytest dla punktu 13.

import sys
import os
sys.path.append(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

import pytest
from unittest import mock
from unittest.mock import MagicMock
import xml.etree.ElementTree as ET
from punkt13 import set_drugs, create_new_drug, save_tree_to_file

# Fixture do tworzenia fikcyjnych leków.
@pytest.fixture
def mock_drugs():
    namespace = "http://www.drugbank.ca"
    drugs = []
    for i in range(5):
        drug = ET.Element(f'{{{namespace}}}drug', attrib={'type': 'biotech'})
        ET.SubElement(drug, f'{{{namespace}}}drugbank-id', attrib={'primary': 'true'}).text = f"DB{i:05}"
        ET.SubElement(drug, f'{{{namespace}}}name').text = f"DrugName{i}"
        ET.SubElement(drug, f'{{{namespace}}}description').text = f"Description of Drug {i}"

        additional_section = ET.SubElement(drug, f'{{{namespace}}}category')
        additional_section.text = f"Category {i}"
        drugs.append(drug)
    return drugs

# Sprawdzamy set_drugs().
def test_set_drugs(mocker, mock_drugs):
    mock_tree = MagicMock()

    # Metoda getroot() na obiekcie mock_tree zwracała elementy XML,
    # a metoda findall() zwracała listę fikcyjnych leków (mock_drugs).
    mock_tree.getroot.return_value.findall.return_value = mock_drugs

    mocker.patch("xml.etree.ElementTree.parse", return_value=mock_tree)
    drugs, _ = set_drugs()
    
    assert drugs == mock_drugs

# Sprawdzamy robienie leku z niepoprawnym id.
@pytest.mark.parametrize("invalid_id", [-1, "abc", None, 3.14])
def test_create_drug_with_invalid_id(invalid_id, mock_drugs):
    with pytest.raises(TypeError):
        create_new_drug(invalid_id, mock_drugs)

# Sprawdzamy robienie leku z pustej bazy.
def test_create_drug_with_empty_database():
    empty_drugs = []
    new_drug = create_new_drug(1000, empty_drugs)

    assert new_drug.find('name') is None
    assert new_drug.find('description') is None

# Sprawdzamy robienie nowego leku.
def test_create_new_drug(mock_drugs):
    new_drug = create_new_drug(1000, mock_drugs)

    assert new_drug.find('drugbank-id').text == "DB01000"
    assert new_drug.find('name') is not None
    assert new_drug.find('description') is not None

# Testy parametryzowane dla robienia nowego leku.
@pytest.mark.parametrize("drug_id", [1010, 2000, 3005])
def test_create_new_drug_param(drug_id, mock_drugs):
    new_drug = create_new_drug(drug_id, mock_drugs)

    assert new_drug.find('drugbank-id').text == f"DB{str(drug_id).zfill(5)}"
    assert new_drug.find('name') is not None
    assert new_drug.find('description') is not None

# Dwa wygenerowane leki nie mają takich samych wartości w atrybutach.
def test_generate_drug_with_unique_attributes(mock_drugs):
    # Podmieniamy random.choice, aby zawsze zwracał różne elementy.
    with mock.patch('random.choice') as mock_choice:
        mock_choice.side_effect = mock_drugs

        # Generujemy z podmienionym random.choice.
        drug1 = create_new_drug(1000, mock_drugs)
        drug2 = create_new_drug(1001, mock_drugs)

        # Zbieramy atrybuty każdego leku w słowniki.
        drug1_attributes = {child.tag: child.text for child in drug1}
        drug2_attributes = {child.tag: child.text for child in drug2}

        # Sprawdzamy, czy atrybuty nie są takie same.
        assert drug1_attributes['name'] != drug2_attributes['name']
        assert drug1_attributes['description'] != drug2_attributes['description']
        assert drug1_attributes['category'] != drug2_attributes['category']

# Test sprawdzający zapis pliku XML.
def test_save_tree_to_file():
    root = ET.Element('root')
    drug = ET.Element('drug', attrib={'type': 'biotech'})
    ET.SubElement(drug, 'drugbank-id').text = 'DB00001'
    ET.SubElement(drug, 'name').text = 'Aspirin'
    ET.SubElement(drug, 'description').text = 'Pain reliever'
    root.append(drug)

    output_path = 'test_output.xml'
    save_tree_to_file(root, output_path)

    # Sprawdzamy, czy plik został zapisany.
    assert os.path.exists(output_path)

    # Sprawdzamy, czy zapisany plik zawiera poprawną zawartość.
    tree = ET.parse(output_path)
    root = tree.getroot()
    drug = root.find('drug')
    assert drug is not None
    assert drug.find('drugbank-id').text == 'DB00001'
    assert drug.find('name').text == 'Aspirin'
    assert drug.find('description').text == 'Pain reliever'

    # Usuwamy plik po teście.
    os.remove(output_path)
