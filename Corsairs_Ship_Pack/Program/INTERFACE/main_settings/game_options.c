string GameOptionsList[50];
int GameOptionsQty = 0;
string GameMasterOptionsList[20]; // LEO: мастер-опции (с под-окнами по дабл-клику) - правая таблица
int GameMasterOptionsQty = 0;

// LEO: ОБЫЧНЫЕ опции (просто вкл/выкл по нажатию) - левая таблица TABLE_GAME_OPTIONS
void GetGameOptionsList()
{
	string s;
	GameOptionsQty = 0;
	for(int i = 0; i < 50; i++)
	{
		s = "";
		switch(i)
		{
			// LEO: автосейвы отсюда УБРАНЫ - они целиком в мастер-опции EnabledAutoSaveMode (правая таблица):
			//   и мастер-тумблер, и типы, и число слотов настраиваются в её окне по дабл-клику.
			case 0: s = "RegionsWorldmap"; break;
			case 1: s = "SimpleSea"; break;
			case 2: s = "ShowBattleMode"; break;
			case 3: s = "SpyglassTextures"; break;
			case 4: s = "ShowBoardMode"; break;
			case 5: s = "EnableSailors"; break;
			case 6: s = "CharVoice"; break;
			case 7: s = "IslandLoader"; break;
			case 8: s = "AltIntIcons"; break;
			case 9: s = "EnabledCMControls"; break;
			case 10: s = "EnabledOldStore"; break;
			case 11: s = "ShowExpLogs"; break;
			case 12: s = "DiscordRPC"; break;
			case 13: s = "ShowGameLog"; break;
			case 14: s = "DirectSail"; break; // Gregg: доплытие между островами
			case 15: s = "SpyglassFromMars"; break; // LEO: труба по CTRL от 3-го лица - с марса/палубы
			case 16: s = "RollingBroadside"; break; // LEO: залп бортом нос->корма
			case 17: s = "SeaSpeakSignals"; break; // LEO: вкл/выкл входящих сигналов переговоров в море
			case 18: s = "SeaCamFreeAzimuth"; break; // LEO: свободная камера в море - орбита не разворачивается за курсом корабля
			case 19: s = "GunTrail"; break; // LEO: дымный след пули на суше
			case 20: s = "ChopBodies"; break; // LEO: расчленение тел при взрывах
			case 21: s = "DialogPortrait"; break; // Gregg: модельный портрет собеседника в диалоге (стиль ПКМ)
			case 22: s = "BlueInterfaceTheme"; break; // LEO: синяя тема интерфейсов (текстуры _blue вместо замены файлов)
		}
		GameOptionsList[GameOptionsQty] = s;
		if(s != "") GameOptionsQty++;
	}
}

// LEO: МАСТЕР-опции (дабл-клик открывает окно тонкой настройки) - правая таблица TABLE_GAME_OPTIONS_MASTER
void GetGameMasterOptionsList()
{
	string s;
	GameMasterOptionsQty = 0;
	for(int i = 0; i < 20; i++)
	{
		s = "";
		switch(i)
		{
			case 0: s = "CharCap"; break;           // Показатели над кораблями и NPC
			case 1: s = "ShipCap"; break;           // Подписи над кораблями
			case 2: s = "RadarEnabled"; break;      // Радар/миникарта
			case 3: s = "ConsumablesHUD"; break;    // Доп. HUD расходников
			case 4: s = "DialogDelay"; break;       // Задержка ввода диалога
			case 5: s = "BoardingSignals"; break;   // Сигналы абордажников
			case 6: s = "FleetFormationCfg"; break; // Выбор формации флота
			case 7: s = "WorldRadarOn"; break;      // LEO: Радар глобальной карты (миникарта глобалки)
			case 8: s = "TimeAccelSettings"; break; // Борода: множители ускорения времени (Shift+R / хоткей) - бой на море/море/суша
			case 9: s = "EnabledAutoSaveMode"; if(bHardcoreGame) continue; break; // LEO: МАСТЕР автосейвов (дабл-клик - число слотов)
			case 10: s = "ProgressAnimation"; break;  // LEO: выбор загрузочной анимации (окно с превью)
		}
		GameMasterOptionsList[GameMasterOptionsQty] = s;
		if(s != "") GameMasterOptionsQty++;
	}
}

// ---- Левая таблица (обычные опции) ----
void ClickGameOptions() {
	ClickOption("TABLE_GAME_OPTIONS");
}
void RightClickGameOptions() {
	RightClickOption("TABLE_GAME_OPTIONS");
}
void SetupGameOptions() {
	// LEO: обычные опции без под-окон - дабл-клик просто повторно тогглит (откатываем, чтобы не менять состояние)
	ClickOption("TABLE_GAME_OPTIONS");
}

// ---- Правая таблица (мастер-опции) ----
void ClickMasterOptions() {
	ClickOption("TABLE_GAME_OPTIONS_MASTER");
}
void RightClickMasterOptions() {
	RightClickOption("TABLE_GAME_OPTIONS_MASTER");
}
// LEO: дабл-клик по мастер-опции открывает её окно тонкой настройки.
// Движок при дабл-клике сначала шлёт обычный click (тоггл) - откатываем его, состояние опции не меняется.
void SetupMasterOptions() {
	string srow = "tr" + GameInterface.TABLE_GAME_OPTIONS_MASTER.select;
	aref row;
	makearef(row, GameInterface.TABLE_GAME_OPTIONS_MASTER.(srow));
	if(row.hidden) return;
	string param = row.currentNode;
	ClickOption("TABLE_GAME_OPTIONS_MASTER");   // откат тоггла от первого клика дабл-клика
	if(param == "CharCap") ShowCharCapWindow(true);
	if(param == "ShipCap") ShowShipCapWindow(true);
	if(param == "RadarEnabled") ShowRadarWindow(true);
	if(param == "ConsumablesHUD") ShowConsumablesWindow(true);
	if(param == "DialogDelay") ShowDialogDelayWindow(true);
	if(param == "BoardingSignals") ShowBoardingSignalsWindow(true);
	if(param == "FleetFormationCfg") ShowFormationWindow(true);
	if(param == "WorldRadarOn") ShowWorldRadarWindow(true); // LEO: окно настроек радара глобалки
	if(param == "TimeAccelSettings") ShowTimeAccelWindow(true); // Борода: окно множителей ускорения времени
	if(param == "EnabledAutoSaveMode") ShowAutoSaveWindow(true); // LEO: окно числа слотов автосейвов по типам
	if(param == "ProgressAnimation") ShowProgressAnimWindow(true); // LEO: окно выбора загрузочной анимации
}
