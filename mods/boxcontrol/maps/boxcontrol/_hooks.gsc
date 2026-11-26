// MYSTERY BOX CONTENTS MOD - not part of the original game. With +set fs_mods "... boxcontrol" (mods/_stack/maps/_modstack.gsc).

register()
{
	maps\_modstack::add( "_zombiemode_ffotd::main_end", maps\boxcontrol\_boxcontrol::main_end );
}
