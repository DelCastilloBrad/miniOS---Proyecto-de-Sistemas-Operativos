
#include "deadlock.h"

/* Check whether Request[i] <= Work. */
static int request_can_be_satisfied(
    const DeadlockSystem *system,
    unsigned int process,
    const unsigned int *work)
{
    unsigned int resource;

    for (resource = 0u;
         resource < system->resource_count;
         resource++)
    {

        if (system->request[process][resource] >
            work[resource])
        {
            return 0;
        }
    }

    return 1;
}

/* Add allocated resources back to Work. */
static void release_allocated_resources(
    const DeadlockSystem *system,
    unsigned int process,
    unsigned int *work)
{
    unsigned int resource;

    for (resource = 0u;
         resource < system->resource_count;
         resource++)
    {

        work[resource] +=
            system->allocation[process][resource];
    }
}

/* Detect processes involved in deadlock. */
int deadlock_detect(
    const DeadlockSystem *system,
    unsigned int *deadlocked,
    unsigned int capacity)
{
    unsigned int work[DEADLOCK_MAX_RESOURCES];
    int finish[DEADLOCK_MAX_PROCESSES];

    unsigned int i;
    unsigned int j;
    unsigned int deadlock_count = 0u;
    int progress;

    if (system == 0 ||
        system->process_count == 0u ||
        system->process_count > DEADLOCK_MAX_PROCESSES ||
        system->resource_count == 0u ||
        system->resource_count > DEADLOCK_MAX_RESOURCES)
    {
        return -1;
    }

    if (deadlocked == 0 ||
        capacity < system->process_count)
    {
        return -1;
    }

    /* Initialize Work with Available. */
    for (j = 0u; j < system->resource_count; j++)
    {
        work[j] = system->available[j];
    }

    /*
     * A process holding no resources cannot be part
     * of a circular resource wait in this model.
     */
    for (i = 0u; i < system->process_count; i++)
    {
        int holding_resources = 0;

        for (j = 0u; j < system->resource_count; j++)
        {
            if (system->allocation[i][j] > 0u)
            {
                holding_resources = 1;
                break;
            }
        }

        finish[i] = !holding_resources;
    }

    /* Search for processes whose requests can be satisfied. */
    do
    {
        progress = 0;

        for (i = 0u; i < system->process_count; i++)
        {
            if (finish[i])
            {
                continue;
            }

            if (request_can_be_satisfied(system, i, work))
            {
                release_allocated_resources(system, i, work);
                finish[i] = 1;
                progress = 1;
            }
        }

    } while (progress);

    /* Processes that cannot finish are deadlocked. */
    for (i = 0u; i < system->process_count; i++)
    {
        if (!finish[i])
        {
            deadlocked[deadlock_count] = i;
            deadlock_count++;
        }
    }

    return (int)deadlock_count;
}
