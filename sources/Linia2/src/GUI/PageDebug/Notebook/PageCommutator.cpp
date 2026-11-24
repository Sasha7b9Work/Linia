 // 2025/10/07 11:46:58 (c) Aleksandr Shevchenko e-mail : Sasha7b9@gmail.com
#include "defines.h"
#include "GUI/PageDebug/Notebook/PageCommutator.h"
#include "GUI/PageDebug/Notebook/Register.h"


PageCommutator *PageCommutator::self = nullptr;


PageCommutator::PageCommutator(wxNotebook *notebook) :
    PageChip(notebook, L("Коммутатор"))
{
    self = this;

    Register *reg1 = new RegFPGA(this, regs[REG::_1_Commutator]);

    std::vector<StructDescription::CommandStruct> commandsBase; //-V827 //-V826
    commandsBase.emplace_back(StructDescription::CommandStruct{ 0b00000, L("Обрыв") });
    commandsBase.emplace_back(StructDescription::CommandStruct{ 0b10001, L("Коллектор") });
    commandsBase.emplace_back(StructDescription::CommandStruct{ 0b10010, L("Эммитер") });
    commandsBase.emplace_back(StructDescription::CommandStruct{ 0b10100, L("Эммитер 1кОм") });
    commandsBase.emplace_back(StructDescription::CommandStruct{ 0b11000, L("Генератор ступенек") });

    std::vector<StructDescription::CommandStruct> commandsS; //-V827 //-V826
    commandsS.emplace_back(StructDescription::CommandStruct{ 0b00, L("Обрыв") });
    commandsS.emplace_back(StructDescription::CommandStruct{ 0b01, L("Эмиттера") });
    commandsS.emplace_back(StructDescription::CommandStruct{ 0b10, L("Генератор ступенек") });

    std::vector<StructDescription> desc1;
    desc1.emplace_back(StructDescription{ 0, 5, L("база"), L("база"), { true, commandsBase } });
    desc1.emplace_back(StructDescription{ 5, 2, L("подложка"), L("подложка"), { true, commandsS }});
    reg1->SetDescriptionBits(0, desc1);

    AppendRegister(reg1);
}
