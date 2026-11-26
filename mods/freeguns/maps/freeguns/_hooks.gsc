// FREE GUN PACK - not part of the original game. With +set fs_mods "... freeguns" (mods/_stack/maps/_modstack.gsc).

register()
{
	maps\_modstack::add( "_zombiemode_ffotd::main_start", maps\freeguns\_freeguns::main_start );
	maps\_modstack::add( "_zombiemode_ffotd::main_end", maps\_modweapons::fix_wall_hints );
}
