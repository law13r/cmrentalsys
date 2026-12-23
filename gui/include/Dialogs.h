#pragma once
#include "AppContext.h"

class QWidget;

// Модальные окна. Ошибки логики показываются внутри них сообщениями.
namespace Dialogs {

// Вход и регистрация. false — пользователь закрыл окно.
bool login(AppContext& app);

// Аренда или бронирование выбранной техники с подсказками. true — заказ оформлен.
bool book(QWidget* parent, AppContext& app, int equipmentId);

// Добавление техники администратором. true — техника добавлена.
bool addEquipment(QWidget* parent, AppContext& app);

// Личные данные и пароль вошедшего пользователя. true — изменения сохранены.
bool editProfile(QWidget* parent, AppContext& app);

} // namespace Dialogs
