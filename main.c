#include "threads.h"
#include "os.h"
#include "diag.h"
#include "time.h"
#include "stdlib.h"
#include "stdio.h"

static const char *unit_name[] = {
	"Zombie",
	"Imp",
	"Hell Knight",
	"Cyberdemon",
	"Marine",
	"Machine Marine",
	"Rocket Marine",
	"BFG Marine"
};

static const unsigned char unit_team[] = {
	0,	// zombie
	0,	// imp
	0,	// hell knight
	0,	// cyberdemon
	1,	// marine
	1,	// machine marine
	1,	// rocket marine
	1	// bfg marine
};

static const int unit_power[] = {
	5,	// zombie
	15,	// imp
	45,	// hell knight
	80,	// cyberdemon
	15,	// marine
	25,	// machine marine
	40,	// rocket marine
	65	// bfg marine
};

static const int unit_toughness[] = {
	10,	// zombie
	15,	// imp
	60,	// hell knight
	140,	// cyberdemon
	30,	// marine
	35,	// machine marine
	40,	// rocket marine
	45	// bfg marine
};

typedef struct
{
	tid_t owner;	// its thread
	int x;
	int y;
	int target;
	unsigned char type;
	int health;
} player_t;

// (svn gave each 1024 bytes, too few for printf)
#define THREAD_STACK 8192

static volatile int numplayers;	// (the players' threads read these while entry fills them in)
static player_t player[1024];
static volatile int teampoints[2] = { 500, 500 };

static void PickSpawn(int *x, int *y)
{
	*x = rand() % 256;
	*y = rand() % 256;
}

static int CountPlayers(int team)
{
	int idx;
	int count = 0;
	for (idx = 0; idx < numplayers; idx++)
	{
		if (unit_team[player[idx].type] == team && player[idx].health > 0)
		{
			count++;
		}
	}
	return count;
}

static void gamecycle(int playerid)
{
	int myplayer = playerid;
	while (1)
	{
		if (teampoints[0] >= 15 || teampoints[1] >= 45)
		{
			yield();	// (the teams are still being picked)
			continue;
		}
		if (player[myplayer].health <= 0)
		{
			yield();	// (dead: nothing more to do)
			continue;
		}
		if (player[myplayer].target == -1)
		{
			while (1)
			{
				if (!numplayers)
				{
					yield();
					continue;
				}
				player[myplayer].target = rand() % numplayers;
				if (unit_team[player[myplayer].type] != unit_team[player[player[myplayer].target].type] && player[player[myplayer].target].health > 0)
				{
					break;		// they're on different teams
				}
				yield();
			}
		}
		if (rand() % 100 > unit_power[player[myplayer].type])
		{
			player[player[myplayer].target].health -= unit_power[player[myplayer].type];
			if (player[player[myplayer].target].health <= 0)
			{
				printf("%s killed %s\n", unit_name[player[myplayer].type], unit_name[player[player[myplayer].target].type]);
				player[myplayer].target = -1;
			}
		}
	}
}

void entry(void)
{
	int idx;
	int cost;
	srand((unsigned)time(0));

	dprintf("Starting game...\n");

	numplayers = 0;
	while (teampoints[0] >= 15 || teampoints[1] >= 45)
	{
		idx = rand() % 8;
		cost = unit_power[idx] + unit_toughness[idx];
		if (cost > teampoints[unit_team[idx]])
		{
			continue;
		}
		teampoints[unit_team[idx]] -= cost;
		PickSpawn(&player[numplayers].x, &player[numplayers].y);
		player[numplayers].type = idx;
		player[numplayers].health = unit_toughness[idx];
		player[numplayers].target = -1;
		player[numplayers].owner = create_thread((thread_func)gamecycle, THREAD_STACK, "i", numplayers);
		numplayers++;
	}
	do
	{
		if (CountPlayers(0) <= 0)
		{
			dprintf("Marines win!\n");
			break;
		}
		else if (CountPlayers(1) <= 0)
		{
			dprintf("Demons win!\n");
			break;
		}
		yield();
	} while (1);
	exit_process();
}
