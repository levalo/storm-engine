#include "interface\main_settings\game_options.c"
#include "interface\main_settings\sound_options.c"

void FillOptionsTable(string table_name)//заполняем таблицу
{
	switch(table_name)
	{
		case "TABLE_GAME_OPTIONS":
			GetGameOptionsList();
			for (i = 0; i < GameOptionsQty; i++) SetDefaultsOptionsTable(table_name, GameOptionsList[i], i+1); // Gregg: < вместо <= — без хвостовой пустой строки (мешала скроллу)
			break;
		case "TABLE_GAME_OPTIONS_MASTER": // LEO: правая таблица мастер-опций (дабл-клик → под-окно)
			GetGameMasterOptionsList();
			for (i = 0; i < GameMasterOptionsQty; i++) SetDefaultsOptionsTable(table_name, GameMasterOptionsList[i], i+1);
			break;
		case "TABLE_SOUND_OPTIONS": 
			GetSoundOptionsList(); 
			for (i = 0; i <= SoundOptionsQty; i++) SetDefaultsOptionsTable(table_name, SoundOptionsList[i], i+1);
			break;
	}
    
    Table_UpdateWindow(table_name);
}

void SetDefaultsOptionsTable(string table_name, string param, int idx) 
{
	string srow = "tr"+idx;
	aref row;
	makearef(row, GameInterface.(table_name).(srow));

	row.hidden = false;
	if (param == "") {
		row.hidden = true;
		return;
	}

	row.currentNode = param;//записываем имя опции - для показа подсказки по ПКМ
	//row.td2.str = GetOptionName(param);
	row.td2.icon.align = "center";
	row.td2.icon.valign = "center";
	row.td2.icon.width = 16;	//умещалось 17 чекбоксов по 14, увеличил размер для теста скролла
	row.td2.icon.height = 16;
	row.td2.icon.group = "CHECKBUTTON_ICON";
	row.td1.str = XI_ConvertString(param);
	if (sti(InterfaceStates.(param)))
	{
		row.td2.icon.image = "check_yes";
		row.td1.color = argb(255,255,255,255);//цвет шрифта
	}
	else
	{
		row.td2.icon.image = "check_no";
		row.td1.color = argb(255,180,180,180);//цвет шрифта
	}
}

void RightClickOption(string table_name) //ПКМ по строке
{
	string srow = "tr" + GameInterface.(table_name).select;
	aref row;
	makearef(row, GameInterface.(table_name).(srow));
	if (row.hidden) return;
	
	ShowSimpleOptionInfo(row.currentNode);
}

void ClickOption(string table_name)
{
	string srow = "tr" + GameInterface.(table_name).select;
	aref row;
	makearef(row, GameInterface.(table_name).(srow));
	if (row.hidden) return;

	string param = row.currentNode;

	if (row.td2.icon.image == "check_yes")
	{
		row.td2.icon.image = "check_no";
		row.td1.color = argb(255,180,180,180);//цвет шрифта
	}
	else
	{
		row.td2.icon.image = "check_yes";
		row.td1.color = argb(255,255,255,255);//цвет шрифта
	}
	Table_UpdateWindow(table_name);

	InterfaceStates.(param) = !sti(InterfaceStates.(param));
	// LEO: живой реворк морского HUD при смене опций, читающихся только в InitBattleInterface (ориентация баров/иконки)
	if (param == "AltIntIcons" || param == "ShipBarsHorizontal")
	{
		ChangeShowIntarface();
		ChangeShowIntarface();
	}
	// LEO: мастер-опции (CharCap/ShipCap/ConsumablesHUD/DialogDelay/BoardingSignals/RadarEnabled/FleetFormationCfg) - их
	//      окна настройки теперь открываются ТОЛЬКО по ДАБЛ-КЛИКУ (SetupMasterOptions), одиночный клик лишь тогглит галку.
	// LEO Этап 3: RadarEnabled — чистая настройка-мастер (вкл/выкл фичи радара), НИЧЕГО «живого» не трогаем здесь
	// (опции открываются и в главном меню, где локации нет → обращение к loadedLocation = краш). Карту показывает хоткей P.
	// LEO: залп нос->корма — живое применение тоггла ко ВСЕМ кораблям в море (ГГ и ИИ) прямо во время боя.
	//      SpyglassFromMars живой не нужен — telescope.c читает InterfaceStates напрямую при каждом входе.
	if (param == "RollingBroadside")
	{
		RollingBroadside_ApplyLive();
	}
	// LEO: синяя тема интерфейсов - флаг в движке плюс запись в engine.ini. Перекрашенные текстуры
	//   лежат рядом с оригиналами под суффиксом _blue, так что менять файлы не нужно. Уже открытые
	//   окна держат прежние текстуры - тема встанет на интерфейсах, открытых после переключения.
	if (param == "BlueInterfaceTheme")
	{
		SetInterfaceTheme(sti(InterfaceStates.BlueInterfaceTheme));
	}
	// LEO: «Регионы на глобальной карте» (текстура моря с границами акваторий) — на лету, если глобалка активна
	if (param == "RegionsWorldmap")
	{
		RegionsWorldmap_ApplyLive();
	}
	// LEO: мастер-галка «Радар (глобальная карта)» — живое вкл/выкл миникарты, если глобалка активна (гард IsEntity внутри)
	if (param == "WorldRadarOn")
	{
		WorldRadar_ApplyLive();
	}
	// LEO: «Свободная камера в море» — атрибут камеры движок читает каждый кадр, так что применяется сразу
	if (param == "SeaCamFreeAzimuth")
	{
		SeaCamFreeAzimuth_ApplyLive();
	}
}
