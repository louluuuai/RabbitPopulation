/* -------------------------------------------------------------------- */
/* File: main.c                                                         */
/* Role: Lab #4 - Rabbit population growth                              */
/* RNG: MT19937 (Matsumoto 2002), fixed seed for reproducibility        */
/* Author: Xuelu AI                                                     */
/* Course: Simulation - ISIMA                                           */
/* -------------------------------------------------------------------- */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "mt19937ar.h"

#define MAX_YEARS 20
#define MAX_AGE   15

#define SEX_FEMALE 0
#define SEX_MALE   1
#define SEX_COUNT  2

/* -------------------------------------------------------------------- */
/* survival_probability                                                  */
/*                                                                       */
/* Lab #4 rules:                                                         */
/*  age 0        : 0.35                                                  */
/*  age 1..9     : 0.60                                                  */
/*  age 10..14   : -0.10 per year                                        */
/*  age 15       : death (0.0)                                           */
/* -------------------------------------------------------------------- */
static double survival_probability(int age)
{
    if (age == 0)
        return 0.35;

    if (age >= 1 && age <= 9)
        return 0.60;

    if (age >= 10 && age <= 14)
        return 0.60 - 0.10 * (double)(age - 9);

    return 0.0;
}

/* -------------------------------------------------------------------- */
/* bernoulli                                                             */
/*                                                                       */
/* Role : Bernoulli trial with probability p                             */
/* RNG  : genrand_real2() from MT19937                                   */
/*                                                                       */
/* Return : 1 with probability p, 0 otherwise                            */
/* -------------------------------------------------------------------- */static int bernoulli(double p)
{
    return (genrand_real2() < p) ? 1 : 0;
}

/* -------------------------------------------------------------------- */
/* uniform_int_inclusive                                                 */
/*                                                                       */
/* Role : Uniform integer in [a, b] using genrand_real2() in [0,1).       */
/* -------------------------------------------------------------------- */
static int uniform_int_inclusive(int a, int b)
{
    int span = (b - a) + 1;
    int v    = a + (int)(genrand_real2() * (double)span);

    if (v < a) v = a;
    if (v > b) v = b;
    return v;
}

/* -------------------------------------------------------------------- */
/* population_total                                                     */
/*                                                                      */
/* Role : Compute total population (all sexes, all ages)                */
/* -------------------------------------------------------------------- */
static uint32_t population_total(uint32_t pop[SEX_COUNT][MAX_AGE + 1])
{
    uint32_t total = 0;
    int      s;
    int      a;

    for (s = 0; s < SEX_COUNT; s++)
        for (a = 0; a <= MAX_AGE; a++)
            total += pop[s][a];

    return total;
}

/* -------------------------------------------------------------------- */
/* main                                                                  */
/* -------------------------------------------------------------------- */
int main(void)
{
    uint32_t pop[SEX_COUNT][MAX_AGE + 1];
    uint32_t next[SEX_COUNT][MAX_AGE + 1];

    int years;
    int year;
    int s;
    int a;

    /* -------------------------------------------------------------- */
    /* Initialize Mersenne Twister with fixed seed (reproducibility)  */
    /* -------------------------------------------------------------- */
    init_genrand(5489UL);

    /* -------------------------------------------------------------- */
    /* Initial condition: 1 adult female + 1 adult male (age 1)        */
    /* -------------------------------------------------------------- */
    for (s = 0; s < SEX_COUNT; s++)
        for (a = 0; a <= MAX_AGE; a++)
            pop[s][a] = 0;

    pop[SEX_FEMALE][1] = 1;
    pop[SEX_MALE][1]   = 1;

    printf("Enter number of years to simulate (1..20): ");
    if (scanf("%d", &years) != 1 || years < 1 || years > MAX_YEARS)
    {
        printf("Invalid input.\n");
        return 1;
    }

    printf("Year 0 : rabbit population = %u\n", population_total(pop));

    /* -------------------------------------------------------------- */
    /* Yearly simulation loop                                          */
    /* -------------------------------------------------------------- */
    for (year = 1; year <= years; year++)
    {
        uint32_t newborn_f = 0;
        uint32_t newborn_m = 0;
        uint32_t adult_males = 0;

        /* Clear next population */
        for (s = 0; s < SEX_COUNT; s++)
            for (a = 0; a <= MAX_AGE; a++)
                next[s][a] = 0;

        /* Count adult males (age >= 1) to allow reproduction */
        for (a = 1; a <= MAX_AGE; a++)
            adult_males += pop[SEX_MALE][a];

        /* -------------------------- */
        /* Reproduction               */
        /* -------------------------- */
        if (adult_males > 0)
        {
            for (a = 1; a <= MAX_AGE; a++)
            {
                uint32_t females = pop[SEX_FEMALE][a];
                uint32_t f;

                for (f = 0; f < females; f++)
                {
                    int litters = uniform_int_inclusive(5, 7);
                    int l;

                    for (l = 0; l < litters; l++)
                    {
                        int babies = uniform_int_inclusive(3, 6);
                        int b;

                        for (b = 0; b < babies; b++)
                        {
                            if (bernoulli(0.5))
                                newborn_m++;
                            else
                                newborn_f++;
                        }
                    }
                }
            }
        }

        next[SEX_FEMALE][0] += newborn_f;
        next[SEX_MALE][0]   += newborn_m;

        /* -------------------------- */
        /* Survival + aging           */
        /* -------------------------- */
        for (s = 0; s < SEX_COUNT; s++)
        {
            for (a = 0; a < MAX_AGE; a++)
            {
                uint32_t n = pop[s][a];
                double   p = survival_probability(a);
                uint32_t i;

                for (i = 0; i < n; i++)
                {
                    if (bernoulli(p))
                        next[s][a + 1]++;
                }
            }
        }

        /* Update population for next year */
        for (s = 0; s < SEX_COUNT; s++)
            for (a = 0; a <= MAX_AGE; a++)
                pop[s][a] = next[s][a];
        
        printf("Year %d : rabbit population = %u\n", year, population_total(pop));
    }

    return 0;
}
