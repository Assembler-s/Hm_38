#include <iostream>
#include <string>
#include <memory>
#include <utility>
#include <windows.h>

using namespace std;

// ==================== ГОТОВИЙ КОД ====================

// Інтерфейс магічного каменю
class IGem
{
public:
    virtual ~IGem() = default;
    virtual string getName() const = 0;
    virtual int getBonus() const = 0;          // додаткова шкода
    virtual string getEffect() const = 0;      // опис ефекту
};

class Ruby : public IGem
{
public:
    ~Ruby()
    {
        cout << "Рубін зруйновано" << endl;
    }

    string getName() const override
    {
        return "Рубін";
    }

    int getBonus() const override
    {
        return 10;
    }

    string getEffect() const override
    {
        return "вогонь";
    }
};

// ===== Ваш код =====

class Sapphire : public IGem
{
public:
    ~Sapphire()
    {
        cout << "Сапфір зруйновано" << endl;
    }

    string getName() const override
    {
        return "Сапфір";
    }

    int getBonus() const override
    {
        return 6;
    }

    string getEffect() const override
    {
        return "холод, ціль сповільнена";
    }
};

class Weapon
{
private:
    string name;
    int baseDamage;
    unique_ptr<IGem> socket;    // спочатку порожній (nullptr)

public:
    Weapon(const string& name, int baseDamage) : name(name), baseDamage(baseDamage)
    {
    }

    void insertGem(unique_ptr<IGem> gem)
    {
        socket = move(gem);     // старий камінь (якщо був) руйнується саме тут

        if (socket)
        {
            cout << name << ": вставлено " << socket->getName() << endl;
        }
    }

    unique_ptr<IGem> removeGem()
    {
        if (!socket)
        {
            cout << name << ": сокет порожній" << endl;
            return nullptr;
        }

        cout << name << ": вийнято " << socket->getName() << endl;
        return move(socket);    // віддаємо володіння тому, хто викликав
    }

    void attack() const
    {
        if (socket)
        {
            int total = baseDamage + socket->getBonus();
            cout << name << " б'є: " << baseDamage << " + " << socket->getBonus()
                << " = " << total << " шкоди (" << socket->getEffect() << ")" << endl;
        }
        else
        {
            cout << name << " б'є: " << baseDamage << " шкоди" << endl;
        }
    }
};

unique_ptr<IGem> createGem(const string& type)
{
    if (type == "sapphire")
    {
        return make_unique<Sapphire>();
    }

    return make_unique<Ruby>();
}

int main()
{
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);

    // 1
    cout << "--- Крок 1 ---" << endl;
    Weapon sword("Меч", 25);
    Weapon axe("Сокира", 40);
    sword.attack();

    // 2
    cout << "\n--- Крок 2 ---" << endl;
    sword.insertGem(createGem("ruby"));
    sword.attack();

    // 3
    cout << "\n--- Крок 3 ---" << endl;
    sword.insertGem(createGem("sapphire"));
    sword.attack();

    // 4
    cout << "\n--- Крок 4 ---" << endl;
    unique_ptr<IGem> gem = sword.removeGem();
    if (gem)
    {
        cout << "У сумці: " << gem->getName() << endl;
    }
    sword.attack();

    // 5
    cout << "\n--- Крок 5 ---" << endl;
    axe.insertGem(move(gem));
    axe.attack();
    if (!gem)
    {
        cout << "Покажчик gem порожній" << endl;
    }

    // 6
    cout << "\n--- Крок 6 ---" << endl;
    axe.removeGem();            // результат не збережено, камінь руйнується одразу
    cout << "Герой упустив камінь у лаву" << endl;
    axe.removeGem();

    // 7
    cout << "\n--- Крок 7 ---" << endl;
    {
        Weapon dagger("Кинджал", 12);
        dagger.insertGem(createGem("ruby"));
        dagger.attack();
    }
    cout << "Кинджал продано торговцю" << endl;

    return 0;
}

/*
  ВІДПОВІДІ НА ЧАСТИНУ «ПОЯСНИ»

  1. unique_ptr единолично владеет объектом. Если бы его можно было скопировать, два указателя
     удалили бы один и тот же объект дважды. Поэтому копирование запрещено (= delete), разрешено
     только перемещение, то есть передача владения. После removeGem() в socket лежит nullptr:
     move передал владение вызывающему, а свой указатель обнулил.
     Внутри insertGem параметр gem — именованная переменная (lvalue), а копировать её нельзя,
     поэтому нужен move, чтобы привести её к rvalue. В вызове sword.insertGem(createGem("ruby"))
     аргумент — временный объект (rvalue), он перемещается сам, без move.

  2. Рубин разрушается в insertGem, в строке socket = move(gem): перемещающее присваивание
     unique_ptr сначала освобождает старый объект, и срабатывает ~Ruby. Руками этого никто не делает.
     Деструктор с delete в Weapon не нужен: при уничтожении Weapon автоматически уничтожается поле
     socket, а деструктор unique_ptr сам делает delete (RAII).
     Шаг 6: removeGem() вернул unique_ptr, но результат нигде не сохранён. Временный объект
     уничтожается в конце выражения, и сапфир разрушается сразу.
     Шаг 7: кинжал уничтожается на выходе из блока { }, вместе с ним уничтожается socket и рубин.
     Поэтому «Рубін зруйновано» выводится раньше, чем «Кинджал продано торговцю».

  3. Камни удаляются через указатель на базовый класс: unique_ptr<IGem> делает delete для IGem*.
     Без virtual в деструкторе IGem вызвался бы только ~IGem, а ~Ruby и ~Sapphire нет.
     Это неопределённое поведение: сообщения о разрушении не выведутся, а ресурсы наследников,
     если бы они были, потекли бы.

  4. unique_ptr — единоличное владение: копировать нельзя, можно только передавать владение
     (move), накладных расходов нет. shared_ptr — совместное владение: счётчик ссылок, объект
     удаляется, когда исчезает последний владелец. weak_ptr — не владеет и не увеличивает счётчик,
     это наблюдатель за объектом shared_ptr; нужен, чтобы разрывать циклические ссылки.
     По умолчанию берут unique_ptr: он самый лёгкий, владелец у объекта один и понятный, а при
     необходимости unique_ptr можно превратить в shared_ptr.
*/