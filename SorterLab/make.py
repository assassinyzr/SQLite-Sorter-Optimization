from pathlib import Path
import difflib,sys
s=Path(sys.argv[1]).read_text(encoding="utf8")
a=s.index("    /* 64-bit integer values cannot")
b=s.index("  }else{",a)
t=s[:a]+"""    int res;
    KeyInfo *pInfo = pTask->pSorter->pKeyInfo;
    /* Never round a 64-bit integer to double. */
    if( p1[1]!=7 && p2[1]!=7 ){
      return vdbeSorterCompareInt(pTask, pbKey2Cached,
          pKey1, nKey1, pKey2, nKey2);
    }
    if( p1[1]==6 ){
      res = sqlite3IntFloatCompare((i64)sqlite3Get8byte(p1+p1[0]),
                                   vdbeSorterGetReal(p2));
    }else{
      res = -sqlite3IntFloatCompare((i64)sqlite3Get8byte(p2+p2[0]),
                                    vdbeSorterGetReal(p1));
    }
    if( res==0 && pInfo->nKeyField>1 ){
      return vdbeSorterCompareTail(pTask, pbKey2Cached,
          pKey1, nKey1, pKey2, nKey2);
    }
    return (pInfo->aSortFlags[0] & KEYINFO_ORDER_DESC) ? -res : res;
"""+s[b:]
Path(sys.argv[2]).write_text(t,encoding="utf8",newline="\n")
Path("numeric.patch").write_text("".join(difflib.unified_diff(s.splitlines(True),t.splitlines(True),"a/sqlite3.c","b/sqlite3.c")),newline="\n")
