/*   This program is free software: you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation, either version 3 of the License, or
 *    (at your option) any later version.
 *
 *    This program is distributed in the hope that it will be useful,
 *    but WITHOUT ANY WARRANTY; without even the implied warranty of
 *    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *    GNU General Public License for more details.
 *
 *    You should have received a copy of the GNU General Public License
 *    along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */
#ifndef _ISO_9660
#define _ISO_9660

#define TAM_SETOR

struct Cvoldesc {
    unsigned char magic[8];
    unsigned char systemid[32];
    unsigned char volumeid[32];
    unsigned char unused[8];
    unsigned char volsize[8];
    unsigned char charset[32];
    unsigned char volsetsize[4];
    unsigned char volseqnum[4];
    unsigned char blocksize[4];
    unsigned char pathsize[8];
    unsigned char lpathloc[4];
    unsigned char olpathloc[4];
    unsigned char mpathloc[4];
    unsigned char ompathloc[4];
    unsigned char rootdir[34];
    unsigned char volumeset[128];
    unsigned char publisher[128];
    unsigned char preparer[128];
    unsigned char application[128];
    unsigned char notice[37];
    unsigned char abstract[37];
    unsigned char biblio[37];
    unsigned char cdate[17];
    unsigned char mdate[17];
    unsigned char xdate[17];
    unsigned char edate[17];
    unsigned char fsvers;
} __attribute__((packed));

struct Cpath {
    unsigned char namelen;
    unsigned char xlen;
    unsigned char dloc[4];
    unsigned char parent[2];
    unsigned char name[1];
} __attribute__((packed));

struct Cdir {
    unsigned char len;
    unsigned char xlen;
    unsigned char dloc[8];
    unsigned char dlen[8];
    unsigned char date[7];
    unsigned char flags;
    unsigned char unitsize;
    unsigned char gapsize;
    unsigned char volseqnum[4];
    unsigned char namelen;
    unsigned char name[1];
} __attribute__((packed));

struct CArquivo {
    char val[256];
};

struct No {
    unsigned int lba;
    unsigned int tam;
    unsigned int descritor;
    char* nome;
};

#endif
